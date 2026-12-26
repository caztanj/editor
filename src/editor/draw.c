typedef enum {
    DRAW_COMMAND_CLEAR,
    DRAW_COMMAND_RECTANGLE,
    DRAW_COMMAND_BOX_BORDER,
    DRAW_COMMAND_HORIZONTAL_LINE,
    DRAW_COMMAND_VERTICAL_LINE,
    DRAW_COMMAND_TEXT,
    DRAW_COMMAND_DIM_BACKDROP,
    DRAW_COMMAND_SHADOW,
    DRAW_COMMAND_HIGHLIGHT_LINE,
    DRAW_COMMAND_SET_CLIP,
    DRAW_COMMAND_CLEAR_CLIP,
    DRAW_COMMAND_SET_CURSOR,
    DRAW_COMMAND_BEGIN_SCROLL_REGION,
    DRAW_COMMAND_END_SCROLL_REGION,
    DRAW_COMMAND_SCROLLBAR,
    DRAW_COMMAND_DIALOG_PANEL,
    DRAW_COMMAND_DIALOG_SEPARATOR,
    DRAW_COMMAND_DIALOG_INPUT_FIELD,
    DRAW_COMMAND_DIALOG_SELECTED_ROW,
    DRAW_COMMAND_DIALOG_BUTTON,
    DRAW_COMMAND_DIALOG_SETTING_VALUE,
    DRAW_COMMAND_STATUS_BAR,
    DRAW_COMMAND_SPLIT_DIVIDER,
} Draw_Command_Kind;

_Static_assert(DRAW_COMMAND_SPLIT_DIVIDER < 256, "Draw_Command_Kind must fit in u8");

typedef struct draw_command {
    String text;
    String secondary_text;
    int x;
    int y;
    int width;
    int height;
    int gutter_width;
    float32 offset_y;
    float32 thumb_height;
    u8 kind;
    u8 style;
    u8 background_style;
    u8 status_external_state;
    bool has_background_style;
    bool cursor_visible;
    bool active;
    bool dim_backdrop;
    bool has_footer;
    bool compact_vertical;
    bool setting_is_boolean;
    bool setting_boolean_value;
    bool status_dirty;
} Draw_Command;

ARRAY_OF(Draw_Command, draw_command, Draw_Command)

typedef struct draw_command_buffer {
    int viewport_width;
    int viewport_height;
    Array_Draw_Command commands;
} Draw_Command_Buffer;

typedef bool (*Renderer_Initialize_Procedure)(void);
typedef void (*Renderer_Shutdown_Procedure)(void);
typedef bool (*Renderer_Get_Viewport_Size_Procedure)(int *output_width, int *output_height);
typedef bool (*Renderer_Poll_Event_Procedure)(Input_Event *output_event, bool wait);
typedef bool (*Renderer_Has_Pending_Events_Procedure)(void);
typedef void (*Renderer_Present_Procedure)(const Draw_Command_Buffer *command_buffer);
typedef bool (*Renderer_Set_Clipboard_Procedure)(String text);
typedef bool (*Renderer_Get_Clipboard_Procedure)(Allocator allocator, String *output_text);
typedef bool (*Renderer_Get_Dialog_Input_Row_Bounds_Procedure)(int panel_start_y, int field_index, float32 *output_minimum_y, float32 *output_maximum_y);

typedef struct renderer {
    const char *name;
    const char *label;
    bool supports_smooth_scroll;
    bool supports_font_size;
    bool uses_graphical_widgets;
    bool shows_editor_scrollbars;
    Renderer_Initialize_Procedure initialize;
    Renderer_Shutdown_Procedure shutdown;
    Renderer_Get_Viewport_Size_Procedure get_viewport_size;
    Renderer_Poll_Event_Procedure poll_event;
    Renderer_Has_Pending_Events_Procedure has_pending_events;
    Renderer_Present_Procedure present;
    Renderer_Set_Clipboard_Procedure set_clipboard;
    Renderer_Get_Clipboard_Procedure get_clipboard;
    Renderer_Get_Dialog_Input_Row_Bounds_Procedure get_dialog_input_row_bounds;
} Renderer;

typedef struct dialog_layout {
    bool visible;
    int start_x;
    int start_y;
    int width;
    int height;
    int list_start_y;
    int list_viewport_rows;
    int list_total_items;
    int list_row_start_x;
    int list_row_end_x;
    float64 list_scroll_position;
    bool has_scrollbar;
    int scrollbar_x;
    float32 scrollbar_thumb_offset_rows;
    float32 scrollbar_thumb_height_rows;
    float32 primary_input_minimum_y;
    float32 primary_input_maximum_y;
    float32 secondary_input_minimum_y;
    float32 secondary_input_maximum_y;
    bool has_search_options;
    int search_options_y;
    int case_option_start_x;
    int case_option_end_x;
    int word_option_start_x;
    int word_option_end_x;
} Dialog_Layout;

typedef struct editor_scrollbar_layout {
    bool visible;
    int view_index;
    int track_x;
    int track_y;
    int track_height;
    int total_rows;
    float32 thumb_offset_rows;
    float32 thumb_height_rows;
} Editor_Scrollbar_Layout;

struct draw_state {
    const Renderer *active_renderer;
    int active_renderer_index;
    int pending_renderer_index;

    Dialog_Layout active_dialog_layout;
    bool dialog_scrollbar_dragging;
    float32 dialog_scrollbar_drag_grab_offset_rows;

    Editor_Scrollbar_Layout editor_view_scrollbars[2];
    int editor_scrollbar_dragging_view;

    int cached_find_in_buffers_location_width;
    int cached_find_in_buffers_match_count;
    int cached_find_in_buffers_maximum_width_limit;

    int cached_find_in_folder_location_width;
    int cached_find_in_folder_match_count;
    int cached_find_in_folder_maximum_width_limit;
};

#define active_renderer                            (active_editor_context->draw_state->active_renderer)
#define active_renderer_index                      (active_editor_context->draw_state->active_renderer_index)
#define pending_renderer_index                     (active_editor_context->draw_state->pending_renderer_index)
#define active_dialog_layout                       (active_editor_context->draw_state->active_dialog_layout)
#define dialog_scrollbar_dragging                  (active_editor_context->draw_state->dialog_scrollbar_dragging)
#define dialog_scrollbar_drag_grab_offset_rows     (active_editor_context->draw_state->dialog_scrollbar_drag_grab_offset_rows)
#define editor_view_scrollbars                     (active_editor_context->draw_state->editor_view_scrollbars)
#define editor_scrollbar_dragging_view             (active_editor_context->draw_state->editor_scrollbar_dragging_view)
#define cached_find_in_buffers_location_width      (active_editor_context->draw_state->cached_find_in_buffers_location_width)
#define cached_find_in_buffers_match_count         (active_editor_context->draw_state->cached_find_in_buffers_match_count)
#define cached_find_in_buffers_maximum_width_limit (active_editor_context->draw_state->cached_find_in_buffers_maximum_width_limit)
#define cached_find_in_folder_location_width       (active_editor_context->draw_state->cached_find_in_folder_location_width)
#define cached_find_in_folder_match_count          (active_editor_context->draw_state->cached_find_in_folder_match_count)
#define cached_find_in_folder_maximum_width_limit  (active_editor_context->draw_state->cached_find_in_folder_maximum_width_limit)

bool active_renderer_supports_smooth_scroll(void) {
    return active_renderer != NULL && active_renderer->supports_smooth_scroll;
}

bool active_renderer_supports_font_size(void) {
    return active_renderer != NULL && active_renderer->supports_font_size;
}

bool active_renderer_uses_graphical_widgets(void) {
    return active_renderer != NULL && active_renderer->uses_graphical_widgets;
}

bool active_renderer_shows_editor_scrollbars(void) {
    return active_renderer != NULL && active_renderer->shows_editor_scrollbars;
}

int clamp_snprintf_length(int written, int capacity) {
    if (written <= 0 || capacity <= 1) return 0;

    return MIN(written, capacity - 1);
}

void resolve_dialog_input_row_bounds(int panel_start_y, int field_index, float32 *output_minimum_y, float32 *output_maximum_y) {
    if (active_renderer != NULL && active_renderer->get_dialog_input_row_bounds != NULL) {
        if (active_renderer->get_dialog_input_row_bounds(panel_start_y, field_index, output_minimum_y, output_maximum_y)) {
            return;
        }
    }

    if (output_minimum_y != NULL) {
        *output_minimum_y = (float32)(panel_start_y + 1 + field_index);
    }

    if (output_maximum_y != NULL) {
        *output_maximum_y = (float32)(panel_start_y + 2 + field_index);
    }
}

void renderer_set_clipboard(String text) {
    if (active_renderer != NULL && active_renderer->set_clipboard != NULL) {
        (void)active_renderer->set_clipboard(text);
    }
}

bool renderer_get_clipboard(Allocator allocator, String *output_text) {
    if (active_renderer != NULL && active_renderer->get_clipboard != NULL) {
        return active_renderer->get_clipboard(allocator, output_text);
    }

    return false;
}

void set_active_dialog_layout(int start_x, int start_y, int width, int height, int list_start_y, int list_viewport_rows, int list_total_items, float64 list_scroll_position) {
    active_dialog_layout = (Dialog_Layout) {
        .visible              = true,
        .start_x              = start_x,
        .start_y              = start_y,
        .width                = width,
        .height               = height,
        .list_start_y         = list_start_y,
        .list_viewport_rows   = list_viewport_rows,
        .list_total_items     = list_total_items,
        .list_row_start_x     = start_x + 1,
        .list_row_end_x       = start_x + width - 1,
        .list_scroll_position = list_scroll_position,
    };
}

void reset_cached_search_display_metrics(void) {
    cached_find_in_buffers_location_width      = 0;
    cached_find_in_buffers_match_count         = -1;
    cached_find_in_buffers_maximum_width_limit = -1;
    cached_find_in_folder_location_width       = 0;
    cached_find_in_folder_match_count          = -1;
    cached_find_in_folder_maximum_width_limit  = -1;
}

Dialog_Scroll_State *get_active_dialog_scroll_state(void) {
    switch (editor_mode) {
        case MODE_SETTINGS:        return &settings_dialog_scroll;
        case MODE_BUFFER_LIST:     return &buffer_dialog_scroll;
        case MODE_ACTIONS:         return &action_dialog_scroll;
        case MODE_KEYBINDINGS:     return &keybindings_dialog_scroll;
        case MODE_SET_SYNTAX:      return &set_syntax_dialog_scroll;
        case MODE_FILE_EXPLORER:   return &file_explorer_scroll;
        case MODE_OPEN_FOLDER:     return &folder_dialog_scroll;
        case MODE_SAVE_AS:         return &save_as_scroll;
        case MODE_FIND_LIST:
        case MODE_FIND_IN_BUFFERS: return &search_list_scroll;
        case MODE_FIND_IN_FOLDER:  return &folder_search_scroll;
        default:                   return NULL;
    }
}

bool has_active_dialog_scroll_animation(void) {
    if (!active_renderer_supports_smooth_scroll()) return false;

    Dialog_Scroll_State *scroll_state = get_active_dialog_scroll_state();

    return scroll_state != NULL && scroll_state->animating;
}

bool update_active_dialog_scroll_animation(void) {
    Dialog_Scroll_State *scroll_state = get_active_dialog_scroll_state();

    if (!scroll_state || !scroll_state->animating) return false;

    if (!active_renderer_supports_smooth_scroll()) {
        scroll_state->position  = scroll_state->target_position;
        scroll_state->animating = false;

        return true;
    }

    u64 now              = get_time_milliseconds();
    float64 delta_seconds = 0.016;

    if (scroll_state->last_update_milliseconds > 0 && now > scroll_state->last_update_milliseconds) {
        delta_seconds = (float64)(now - scroll_state->last_update_milliseconds) / 1000.0;
        delta_seconds = MIN(MAX(0.001, delta_seconds), 0.05);
    }

    scroll_state->last_update_milliseconds = now;

    float64 difference = scroll_state->target_position - scroll_state->position;

    if (absolute_float64(difference) < 0.01) {
        scroll_state->position  = scroll_state->target_position;
        scroll_state->animating = false;

        return true;
    }

    float64 decay_argument = delta_seconds * 28.0;
    float64 step_factor    = 1.0 - 1.0 / (1.0 + decay_argument + 0.5 * decay_argument * decay_argument);

    scroll_state->position += difference * step_factor;

    if (absolute_float64(scroll_state->target_position - scroll_state->position) < 0.01) {
        scroll_state->position  = scroll_state->target_position;
        scroll_state->animating = false;
    }

    return true;
}

typedef struct dialog_scrollbar_metrics {
    bool visible;
    float32 thumb_offset_rows;
    float32 thumb_height_rows;
} Dialog_Scrollbar_Metrics;

Dialog_Scrollbar_Metrics compute_dialog_scrollbar_metrics(int viewport_rows, int total_items, float64 scroll_position) {
    if (viewport_rows <= 0 || total_items <= viewport_rows) {
        return (Dialog_Scrollbar_Metrics) { 0 };
    }

    float64 maximum_scroll = (float64)(total_items - viewport_rows);
    float64 clamped_scroll = MIN(MAX(0.0, scroll_position), maximum_scroll);
    float32 thumb_height   = MAX(1.0f, ((float32)viewport_rows * (float32)viewport_rows) / (float32)total_items);

    if (thumb_height > (float32)viewport_rows) {
        thumb_height = (float32)viewport_rows;
    }

    float32 maximum_thumb_offset = MAX(0.0f, (float32)viewport_rows - thumb_height);
    float32 thumb_offset         = (maximum_scroll > 0.0) ? (float32)((clamped_scroll / maximum_scroll) * (float64)maximum_thumb_offset) : 0.0f;

    thumb_offset = MIN(MAX(0.0f, thumb_offset), maximum_thumb_offset);

    return (Dialog_Scrollbar_Metrics) {
        .visible           = true,
        .thumb_offset_rows = thumb_offset,
        .thumb_height_rows = thumb_height,
    };
}

int count_utf8_display_columns(String text, int start_index, int end_index) {
    int limit   = MIN(end_index, text.count);
    int columns = 0;

    int byte_index = MAX(0, start_index);

    while (byte_index < limit) {
        int span = utf8_character_byte_count(text, byte_index);

        if (span <= 0) break;

        columns    += utf8_character_display_width(text, byte_index, span);
        byte_index += span;
    }

    return columns;
}

void append_truncated_utf8_text(String *output, String text, int start_index, int maximum_columns, int *columns_written) {
    int byte_index = MAX(0, start_index);
    int written    = 0;

    while (byte_index < text.count) {
        int span = utf8_character_byte_count(text, byte_index);

        if (span <= 0) break;

        int character_width = utf8_character_display_width(text, byte_index, span);

        if (character_width == 0) {
            if (written > 0) {
                string_append_bytes(output, text.data + byte_index, span);
            }

            byte_index += span;
            continue;
        }

        if (written + character_width > maximum_columns) {
            break;
        }

        if (span == 1 && (text.data[byte_index] < 32 || text.data[byte_index] == 127)) {
            string_append_byte(output, ' ');
        } else {
            string_append_bytes(output, text.data + byte_index, span);
        }

        byte_index += span;
        written    += character_width;
    }

    *columns_written = written;
}

Draw_Command_Buffer draw_command_buffer_new(int viewport_width, int viewport_height) {
    return (Draw_Command_Buffer) {
        .viewport_width  = viewport_width,
        .viewport_height = viewport_height,
        .commands        = array_draw_command_new_with_allocator(temporary_allocator),
    };
}

void push_clear_command(Draw_Command_Buffer *command_buffer, Render_Style style) {
    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind  = DRAW_COMMAND_CLEAR,
        .style = style,
    });
}

void push_rectangle_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height, Render_Style style) {
    if (width <= 0 || height <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_RECTANGLE,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = height,
    });
}

void push_box_border_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height, Render_Style style) {
    if (width <= 0 || height <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_BOX_BORDER,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = height,
    });
}

void push_horizontal_line_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, Render_Style style) {
    if (width <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_HORIZONTAL_LINE,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = 1,
    });
}

void push_vertical_line_command(Draw_Command_Buffer *command_buffer, int x, int y, int height, Render_Style style) {
    if (height <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_VERTICAL_LINE,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = 1,
        .height = height,
    });
}

void push_temporary_text_command(Draw_Command_Buffer *command_buffer, int x, int y, Render_Style style, String text) {
    if (text.count <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind  = DRAW_COMMAND_TEXT,
        .style = style,
        .x     = x,
        .y     = y,
        .text  = text,
    });
}

void push_text_command(Draw_Command_Buffer *command_buffer, int x, int y, Render_Style style, String text) {
    if (text.count <= 0) return;
    push_temporary_text_command(command_buffer, x, y, style, string_clone_with_allocator(text, temporary_allocator));
}

void push_temporary_text_with_background_command(Draw_Command_Buffer *command_buffer, int x, int y, Render_Style foreground_style, Render_Style background_style, String text) {
    if (text.count <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind                 = DRAW_COMMAND_TEXT,
        .style                = foreground_style,
        .has_background_style = true,
        .background_style     = background_style,
        .x                    = x,
        .y                    = y,
        .text                 = text,
    });
}

void push_text_with_background_command(Draw_Command_Buffer *command_buffer, int x, int y, Render_Style foreground_style, Render_Style background_style, String text) {
    if (text.count <= 0) return;
    push_temporary_text_with_background_command(command_buffer, x, y, foreground_style, background_style, string_clone_with_allocator(text, temporary_allocator));
}

void push_cstring_command(Draw_Command_Buffer *command_buffer, int x, int y, Render_Style style, const char *cstring) {
    if (!cstring || cstring[0] == '\0') return;
    push_temporary_text_command(command_buffer, x, y, style, string_from_constant_cstring((char *)cstring));
}

void push_dim_backdrop_command(Draw_Command_Buffer *command_buffer) {
    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind = DRAW_COMMAND_DIM_BACKDROP,
    });
}

void push_shadow_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height, Render_Style style) {
    if (width <= 0 || height <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_SHADOW,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = height,
    });
}

void push_highlight_line_command(Draw_Command_Buffer *command_buffer, int x, int y, int width) {
    if (width <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_HIGHLIGHT_LINE,
        .style  = RENDER_STYLE_CURRENT_LINE,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = 1,
    });
}

void push_set_clip_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height) {
    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_SET_CLIP,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = height,
    });
}

void push_clear_clip_command(Draw_Command_Buffer *command_buffer) {
    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind = DRAW_COMMAND_CLEAR_CLIP,
    });
}

void push_cursor_command(Draw_Command_Buffer *command_buffer, int x, int y, bool visible) {
    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind           = DRAW_COMMAND_SET_CURSOR,
        .x              = x,
        .y              = y,
        .cursor_visible = visible,
    });
}

void push_begin_scroll_region_command_with_gutter(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height, Render_Style background_style, float32 offset_y, int gutter_width) {
    if (width <= 0 || height <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind         = DRAW_COMMAND_BEGIN_SCROLL_REGION,
        .style        = background_style,
        .x            = x,
        .y            = y,
        .width        = width,
        .height       = height,
        .gutter_width = gutter_width,
        .offset_y     = offset_y,
    });
}

void push_begin_scroll_region_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height, Render_Style background_style, float32 offset_y) {
    push_begin_scroll_region_command_with_gutter(command_buffer, x, y, width, height, background_style, offset_y, 0);
}

void push_end_scroll_region_command(Draw_Command_Buffer *command_buffer) {
    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind = DRAW_COMMAND_END_SCROLL_REGION,
    });
}

void push_scrollbar_command(Draw_Command_Buffer *command_buffer, int x, int y, int height, Render_Style style, float32 thumb_offset_rows, float32 thumb_height_rows, bool active) {
    if (height <= 0 || thumb_height_rows <= 0.0f) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind         = DRAW_COMMAND_SCROLLBAR,
        .style        = style,
        .x            = x,
        .y            = y,
        .width        = 1,
        .height       = height,
        .offset_y     = thumb_offset_rows,
        .thumb_height = thumb_height_rows,
        .active       = active,
    });
}

void push_dialog_panel_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, int height, const char *title, const char *right_badge, bool dim_backdrop, bool has_footer) {
    if (width <= 0 || height <= 0) return;

    String cloned_title = (title != NULL && title[0] != '\0') ? string_from_cstring_with_allocator((char *)title, temporary_allocator) : (String) { 0 };
    String cloned_badge = (right_badge != NULL && right_badge[0] != '\0') ? string_from_cstring_with_allocator((char *)right_badge, temporary_allocator) : (String) { 0 };

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind           = DRAW_COMMAND_DIALOG_PANEL,
        .text           = cloned_title,
        .secondary_text = cloned_badge,
        .x              = x,
        .y              = y,
        .width          = width,
        .height         = height,
        .dim_backdrop   = dim_backdrop,
        .has_footer     = has_footer,
    });
}

void push_dialog_separator_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, Render_Style style) {
    if (width <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_DIALOG_SEPARATOR,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = 1,
    });
}

void push_dialog_input_field_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, bool active, bool compact_vertical) {
    if (width <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind             = DRAW_COMMAND_DIALOG_INPUT_FIELD,
        .x                = x,
        .y                = y,
        .width            = width,
        .height           = 1,
        .active           = active,
        .compact_vertical = compact_vertical,
    });
}

void push_dialog_selected_row_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, Render_Style style) {
    if (width <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_DIALOG_SELECTED_ROW,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = width,
        .height = 1,
    });
}

void push_dialog_button_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, const char *label, bool active) {
    if (width <= 0 || !label) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_DIALOG_BUTTON,
        .text   = string_from_cstring_with_allocator((char *)label, temporary_allocator),
        .x      = x,
        .y      = y,
        .width  = width,
        .height = 1,
        .active = active,
    });
}

void push_dialog_setting_value_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, Render_Style style, const char *decorated_value, const char *plain_value, bool selected, bool is_boolean, bool boolean_value) {
    if (width <= 0) return;

    String cloned_decorated = (decorated_value != NULL && decorated_value[0] != '\0') ? string_from_cstring_with_allocator((char *)decorated_value, temporary_allocator) : (String) { 0 };
    String cloned_plain     = (plain_value != NULL && plain_value[0] != '\0') ? string_from_cstring_with_allocator((char *)plain_value, temporary_allocator) : (String) { 0 };

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind                  = DRAW_COMMAND_DIALOG_SETTING_VALUE,
        .text                  = cloned_decorated,
        .secondary_text        = cloned_plain,
        .style                 = style,
        .x                     = x,
        .y                     = y,
        .width                 = width,
        .height                = 1,
        .active                = selected,
        .setting_is_boolean    = is_boolean,
        .setting_boolean_value = boolean_value,
    });
}

void push_status_bar_command(Draw_Command_Buffer *command_buffer, int x, int y, int width, Render_Style style, bool active, String filename, String position_text, bool dirty, u8 external_state) {
    if (width <= 0) return;

    String cloned_filename = (filename.count > 0) ? string_clone_with_allocator(filename, temporary_allocator) : (String) { 0 };
    String cloned_position = (position_text.count > 0) ? string_clone_with_allocator(position_text, temporary_allocator) : (String) { 0 };

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind                  = DRAW_COMMAND_STATUS_BAR,
        .style                 = style,
        .x                     = x,
        .y                     = y,
        .width                 = width,
        .height                = 1,
        .text                  = cloned_filename,
        .secondary_text        = cloned_position,
        .active                = active,
        .status_dirty          = dirty,
        .status_external_state = external_state,
    });
}

void push_split_divider_command(Draw_Command_Buffer *command_buffer, int x, int y, int height, Render_Style style) {
    if (height <= 0) return;

    array_draw_command_add(&command_buffer->commands, (Draw_Command) {
        .kind   = DRAW_COMMAND_SPLIT_DIVIDER,
        .style  = style,
        .x      = x,
        .y      = y,
        .width  = 1,
        .height = height,
    });
}

typedef struct view_draw_state {
    Buffer *buffer;
    View_Buffer_State *view_state;
    const Syntax_Definition *syntax;
    Syntax_Line_State syntax_state;
    int start_x;
    int width;
    int gutter_width;
    int text_width;
    int file_row;
    int wrap_row;
    int selection_start_x;
    int selection_start_y;
    int selection_end_x;
    int selection_end_y;
    bool is_active_view;
    bool show_git_gutter;
    int cached_line_row;
    int cached_line_visual_rows;
    u8 *cached_syntax_tokens;
    Syntax_Line_State cached_next_syntax_state;
    bool has_matching_bracket;
    int bracket_source_x;
    int bracket_source_y;
    int bracket_match_x;
    int bracket_match_y;
} View_Draw_State;

Render_Style render_style_for_syntax_token(Syntax_Token token) {
    switch (token) {
        case SYNTAX_TOKEN_COMMENT:      return RENDER_STYLE_SYNTAX_COMMENT;
        case SYNTAX_TOKEN_STRING:       return RENDER_STYLE_SYNTAX_STRING;
        case SYNTAX_TOKEN_NUMBER:       return RENDER_STYLE_SYNTAX_NUMBER;
        case SYNTAX_TOKEN_KEYWORD:      return RENDER_STYLE_SYNTAX_KEYWORD;
        case SYNTAX_TOKEN_TYPE:         return RENDER_STYLE_SYNTAX_TYPE;
        case SYNTAX_TOKEN_PREPROCESSOR: return RENDER_STYLE_SYNTAX_PREPROCESSOR;
        case SYNTAX_TOKEN_NORMAL:
        default:                        return RENDER_STYLE_NORMAL;
    }
}

View_Draw_State initialize_view_draw_state(Buffer *buffer, View_Buffer_State *view_state, int start_x, int view_width, bool is_active_view) {
    View_Draw_State state = {
        .buffer          = buffer,
        .view_state      = view_state,
        .start_x         = start_x,
        .width           = view_width,
        .gutter_width    = get_gutter_width_for_width(buffer, view_width),
        .file_row        = view_state->row_offset,
        .wrap_row        = settings.line_wrap ? view_state->wrap_offset : 0,
        .is_active_view  = is_active_view,
        .show_git_gutter = buffer_shows_git_gutter(buffer),
        .cached_line_row = -1,
    };

    state.text_width = MAX(0, view_width - state.gutter_width);

    if (settings.syntax_highlighting) {
        state.syntax       = find_syntax_for_buffer(buffer);
        state.syntax_state = syntax_get_line_start_state(state.syntax, buffer, state.file_row);
    }

    if (view_state->has_selection) {
        get_selection_range(buffer, view_state, &state.selection_start_x, &state.selection_start_y, &state.selection_end_x, &state.selection_end_y);
    }

    if (settings.highlight_matching_brackets && is_active_view && editor_mode == MODE_NORMAL && buffer->lines.count > 0) {
        state.has_matching_bracket = find_matching_bracket_for_position(buffer, view_state->cursor_x, view_state->cursor_y, 4000, &state.bracket_source_x, &state.bracket_source_y, &state.bracket_match_x, &state.bracket_match_y);
    }

    return state;
}

int compute_leading_indent_columns(String line, int tab_width) {
    int columns = 0;

    for (int i = 0; i < line.count; i++) {
        u8 byte = line.data[i];

        if (byte == '\r') continue;

        if (byte == ' ') {
            columns += 1;
        } else if (byte == '\t') {
            columns += tab_width - (columns % tab_width);
        } else {
            break;
        }
    }

    return columns;
}

typedef struct column_range {
    int start_column;
    int end_column;
} Column_Range;

bool column_is_in_ranges(int column, const Column_Range *ranges, int range_count) {
    for (int i = 0; i < range_count; i++) {
        if (column >= ranges[i].start_column && column < ranges[i].end_column) {
            return true;
        }
    }

    return false;
}

bool column_is_in_list(int column, const int *columns, int column_count) {
    for (int i = 0; i < column_count; i++) {
        if (columns[i] == column) {
            return true;
        }
    }

    return false;
}

void render_visible_line_with_cursors(Draw_Command_Buffer *command_buffer, int start_x, int y, String line, const u8 *syntax_tokens, int column_offset, int maximum_width, const Column_Range *selection_ranges, int selection_range_count, const int *secondary_cursor_columns, int secondary_cursor_count, const int *matching_bracket_columns, int matching_bracket_count, int tab_width) {
    if (maximum_width <= 0) return;

    static const u8 syntax_token_to_render_style[] = {
        [SYNTAX_TOKEN_NORMAL]       = RENDER_STYLE_NORMAL,
        [SYNTAX_TOKEN_COMMENT]      = RENDER_STYLE_SYNTAX_COMMENT,
        [SYNTAX_TOKEN_STRING]       = RENDER_STYLE_SYNTAX_STRING,
        [SYNTAX_TOKEN_NUMBER]       = RENDER_STYLE_SYNTAX_NUMBER,
        [SYNTAX_TOKEN_KEYWORD]      = RENDER_STYLE_SYNTAX_KEYWORD,
        [SYNTAX_TOKEN_TYPE]         = RENDER_STYLE_SYNTAX_TYPE,
        [SYNTAX_TOKEN_PREPROCESSOR] = RENDER_STYLE_SYNTAX_PREPROCESSOR,
    };

    bool show_indent_guides    = settings.indent_guides && tab_width > 0;
    int leading_indent_columns = show_indent_guides ? compute_leading_indent_columns(line, tab_width) : 0;
    int render_column          = 0;
    int written                = 0;
    int run_start_x            = 0;
    Render_Style run_style     = RENDER_STYLE_NORMAL;
    int run_capacity           = MAX(64, MIN(line.count * 3 + 16, maximum_width * 4 + 16));
    String run_text            = string_new_uninitialized_with_capacity_and_allocator(run_capacity, temporary_allocator);

    int i = 0;
    while (i < line.count && written < maximum_width) {
        u8 byte = line.data[i];

        if (byte == '\r') {
            i += 1;
            continue;
        }

        if (byte == '\t') {
            int spaces = tab_width - (render_column % tab_width);

            for (int space_index = 0; space_index < spaces && written < maximum_width; space_index++) {
                if (render_column >= column_offset) {
                    bool is_secondary_cursor = (secondary_cursor_count > 0) && column_is_in_list(render_column, secondary_cursor_columns, secondary_cursor_count);
                    bool highlighted         = (selection_range_count > 0)  && column_is_in_ranges(render_column, selection_ranges, selection_range_count);
                    bool draw_indent_guide   = show_indent_guides && (render_column % tab_width == 0) && (render_column < leading_indent_columns);

                    Render_Style base_style = draw_indent_guide   ? RENDER_STYLE_INDENT_GUIDE     : RENDER_STYLE_NORMAL;
                    Render_Style cell_style = is_secondary_cursor ? RENDER_STYLE_SECONDARY_CURSOR : (highlighted ? RENDER_STYLE_SELECTION : base_style);

                    if (run_text.count > 0 && cell_style != run_style) {
                        push_text_command(command_buffer, start_x + run_start_x, y, run_style, run_text);
                        run_text.count = 0;
                    }

                    if (run_text.count == 0) {
                        run_start_x = written;
                        run_style   = cell_style;
                    }

                    if (draw_indent_guide) {
                        string_append_bytes(&run_text, "\xe2\x94\x82", 3);
                    } else if (run_text.count < run_text.capacity) {
                        run_text.data[run_text.count++] = ' ';
                    } else {
                        string_append_byte(&run_text, ' ');
                    }

                    written += 1;
                }

                render_column += 1;
            }

            i += 1;
        } else {
            int span            = (byte < 0x80) ? 1 : utf8_character_byte_count(line, i);

            if (span <= 0) break;

            int character_width = (byte < 0x80) ? 1 : utf8_character_display_width(line, i, span);

            if (character_width == 0) {
                if (render_column > column_offset && written > 0) {
                    string_append_bytes(&run_text, line.data + i, span);
                }

                i += span;
                continue;
            }

            if (character_width == 2) {
                if (render_column + 2 <= column_offset) {
                    render_column += 2;
                    i             += span;
                    continue;
                }

                if (render_column == column_offset - 1 || written + 2 > maximum_width) {
                    int visible_column       = (render_column == column_offset - 1) ? (render_column + 1) : render_column;
                    bool is_secondary_cursor = (secondary_cursor_count > 0) && column_is_in_list(visible_column, secondary_cursor_columns, secondary_cursor_count);
                    bool highlighted         = (selection_range_count > 0)  && column_is_in_ranges(visible_column, selection_ranges, selection_range_count);

                    Render_Style base_style = RENDER_STYLE_NORMAL;

                    if (syntax_tokens) {
                        u8 token   = syntax_tokens[i];
                        base_style = (token < (u8)(sizeof(syntax_token_to_render_style) / sizeof(syntax_token_to_render_style[0]))) ? (Render_Style)syntax_token_to_render_style[token] : RENDER_STYLE_NORMAL;
                    }

                    Render_Style cell_style = is_secondary_cursor ? RENDER_STYLE_SECONDARY_CURSOR : (highlighted ? RENDER_STYLE_SELECTION : base_style);

                    if (run_text.count > 0 && cell_style != run_style) {
                        push_text_command(command_buffer, start_x + run_start_x, y, run_style, run_text);
                        run_text.count = 0;
                    }

                    if (run_text.count == 0) {
                        run_start_x = written;
                        run_style   = cell_style;
                    }

                    string_append_byte(&run_text, ' ');

                    written       += 1;
                    render_column += 2;
                    i             += span;
                    continue;
                }

                bool is_secondary_cursor = (secondary_cursor_count > 0) && (column_is_in_list(render_column, secondary_cursor_columns, secondary_cursor_count) || column_is_in_list(render_column + 1, secondary_cursor_columns, secondary_cursor_count));
                bool highlighted         = (selection_range_count > 0)  && (column_is_in_ranges(render_column, selection_ranges, selection_range_count) || column_is_in_ranges(render_column + 1, selection_ranges, selection_range_count));

                Render_Style base_style = RENDER_STYLE_NORMAL;

                if (syntax_tokens) {
                    u8 token   = syntax_tokens[i];
                    base_style = (token < (u8)(sizeof(syntax_token_to_render_style) / sizeof(syntax_token_to_render_style[0]))) ? (Render_Style)syntax_token_to_render_style[token] : RENDER_STYLE_NORMAL;
                }

                Render_Style cell_style = is_secondary_cursor ? RENDER_STYLE_SECONDARY_CURSOR : (highlighted ? RENDER_STYLE_SELECTION : base_style);

                if (run_text.count > 0 && cell_style != run_style) {
                    push_text_command(command_buffer, start_x + run_start_x, y, run_style, run_text);
                    run_text.count = 0;
                }

                if (run_text.count == 0) {
                    run_start_x = written;
                    run_style   = cell_style;
                }

                string_append_bytes(&run_text, line.data + i, span);

                written       += 2;
                render_column += 2;
                i             += span;
                continue;
            }

            if (render_column >= column_offset) {
                bool is_secondary_cursor = (secondary_cursor_count > 0) && column_is_in_list(render_column, secondary_cursor_columns, secondary_cursor_count);
                bool highlighted         = (selection_range_count > 0)  && column_is_in_ranges(render_column, selection_ranges, selection_range_count);
                bool is_matching_bracket = (matching_bracket_count > 0) && column_is_in_list(render_column, matching_bracket_columns, matching_bracket_count);
                bool draw_indent_guide   = (span == 1 && byte == ' ') && show_indent_guides && (render_column % tab_width == 0) && (render_column < leading_indent_columns);

                Render_Style base_style = RENDER_STYLE_NORMAL;
                if (draw_indent_guide) {
                    base_style = RENDER_STYLE_INDENT_GUIDE;
                } else if (syntax_tokens) {
                    u8 token   = syntax_tokens[i];
                    base_style = (token < (u8)(sizeof(syntax_token_to_render_style) / sizeof(syntax_token_to_render_style[0]))) ? (Render_Style)syntax_token_to_render_style[token] : RENDER_STYLE_NORMAL;
                }

                Render_Style cell_style = is_secondary_cursor ? RENDER_STYLE_SECONDARY_CURSOR : (highlighted ? RENDER_STYLE_SELECTION : (is_matching_bracket ? RENDER_STYLE_MATCHING_BRACKET : base_style));

                if (run_text.count > 0 && cell_style != run_style) {
                    push_text_command(command_buffer, start_x + run_start_x, y, run_style, run_text);
                    run_text.count = 0;
                }

                if (run_text.count == 0) {
                    run_start_x = written;
                    run_style   = cell_style;
                }

                if (draw_indent_guide) {
                    string_append_bytes(&run_text, "\xe2\x94\x82", 3);
                } else if (span == 1) {
                    u8 ch = (byte < 32 || byte == 127) ? '?' : byte;
                    if (run_text.count < run_text.capacity) {
                        run_text.data[run_text.count++] = ch;
                    } else {
                        string_append_byte(&run_text, ch);
                    }
                } else {
                    string_append_bytes(&run_text, line.data + i, span);
                }

                written += 1;
            }

            render_column += 1;
            i             += span;
        }
    }

    if (run_text.count > 0) {
        push_text_command(command_buffer, start_x + run_start_x, y, run_style, run_text);
    }
}

void render_visible_line_with_tab_width(Draw_Command_Buffer *command_buffer, int start_x, int y, String line, const u8 *syntax_tokens, int column_offset, int maximum_width, int selection_start_column, int selection_end_column, int tab_width) {
    Column_Range range = {
        .start_column = selection_start_column,
        .end_column   = selection_end_column,
    };

    int range_count = (selection_start_column >= 0 && selection_end_column > selection_start_column) ? 1 : 0;

    render_visible_line_with_cursors(command_buffer, start_x, y, line, syntax_tokens, column_offset, maximum_width, range_count > 0 ? &range : NULL, range_count, NULL, 0, NULL, 0, tab_width);
}

void render_visible_line(Draw_Command_Buffer *command_buffer, int start_x, int y, String line, const u8 *syntax_tokens, int column_offset, int maximum_width, int selection_start_column, int selection_end_column) {
    render_visible_line_with_tab_width(command_buffer, start_x, y, line, syntax_tokens, column_offset, maximum_width, selection_start_column, selection_end_column, get_tab_width());
}

void append_cursor_selection_range_for_line(const Buffer *buffer, const Cursor_State *cursor, int file_row, String line, int tab_width, Column_Range *ranges, int *range_count) {
    if (!cursor->has_selection) return;

    int start_x = 0;
    int start_y = 0;
    int end_x   = 0;
    int end_y   = 0;

    get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);

    if (file_row < start_y || file_row > end_y) return;

    int byte_start   = (file_row == start_y) ? start_x : 0;
    int byte_end     = (file_row == end_y) ? end_x : line.count;
    int start_column = line_byte_to_render_column_with_tab_width(line, byte_start, tab_width);
    int end_column   = line_byte_to_render_column_with_tab_width(line, byte_end, tab_width);

    if (end_column > start_column) {
        ranges[*range_count] = (Column_Range) {
            .start_column = start_column,
            .end_column   = end_column,
        };

        *range_count += 1;
    }
}

void render_view_row(Draw_Command_Buffer *command_buffer, View_Draw_State *state, int y) {
    Buffer *active                = state->buffer;
    View_Buffer_State *view_state = state->view_state;
    bool is_current_line          = settings.highlight_current_line && state->is_active_view && state->file_row < active->lines.count && view_state_has_cursor_on_line(view_state, state->file_row);

    if (state->gutter_width > 0 && state->file_row < active->lines.count && state->wrap_row == 0) {
        int number_columns = state->show_git_gutter ? (state->gutter_width - 2) : (state->gutter_width - 1);
        char number_buffer[32];

        int number_length         = snprintf(number_buffer, sizeof(number_buffer), "%*d ", number_columns, state->file_row + 1);
        Render_Style gutter_style = is_current_line ? RENDER_STYLE_CURRENT_LINE_GUTTER : RENDER_STYLE_GUTTER;

        push_text_command(command_buffer, state->start_x, y, gutter_style, (String) { .data = (u8 *)number_buffer, .count = number_length });
    }

    if (state->file_row < active->lines.count) {
        String line   = active->lines.data[state->file_row];
        int tab_width = get_buffer_tab_width(active);

        if (state->cached_line_row != state->file_row) {
            state->cached_line_row          = state->file_row;
            state->cached_line_visual_rows  = get_line_visual_rows_with_tab_width(line, state->text_width, tab_width);
            state->cached_syntax_tokens     = NULL;
            state->cached_next_syntax_state = state->syntax_state;

            if (state->syntax != NULL) {
                if (line.count > 0) {
                    state->cached_syntax_tokens = memory_allocate_uninitialized(temporary_allocator, (s64)line.count);
                }

                state->cached_next_syntax_state = syntax_highlight_line(state->syntax, line, state->syntax_state, state->cached_syntax_tokens);
            }
        }

        int column_start  = settings.line_wrap ? state->wrap_row * state->text_width : view_state->column_offset;
        u8 *syntax_tokens = state->cached_syntax_tokens;

        Column_Range single_range      = { 0 };
        Column_Range *selection_ranges = &single_range;

        int selection_range_count      = 0;
        int *secondary_cursor_columns  = NULL;
        int secondary_cursor_count     = 0;

        if (view_state->extra_cursors.count == 0) {
            if (view_state->has_selection && state->file_row >= state->selection_start_y && state->file_row <= state->selection_end_y) {
                int byte_start   = (state->file_row == state->selection_start_y) ? state->selection_start_x : 0;
                int byte_end     = (state->file_row == state->selection_end_y)   ? state->selection_end_x   : line.count;
                int start_column = line_byte_to_render_column_with_tab_width(line, byte_start, tab_width);
                int end_column   = line_byte_to_render_column_with_tab_width(line, byte_end, tab_width);

                if (end_column > start_column) {
                    single_range          = (Column_Range) { .start_column = start_column, .end_column = end_column };
                    selection_range_count = 1;
                }
            }
        } else {
            int maximum_cursors = 1 + view_state->extra_cursors.count;

            selection_ranges = memory_allocate_uninitialized(temporary_allocator, sizeof(Column_Range) * (s64)maximum_cursors);

            Cursor_State primary = get_primary_cursor_state(view_state);

            append_cursor_selection_range_for_line(active, &primary, state->file_row, line, tab_width, selection_ranges, &selection_range_count);

            for (int i = 0; i < view_state->extra_cursors.count; i++) {
                append_cursor_selection_range_for_line(active, &view_state->extra_cursors.data[i], state->file_row, line, tab_width, selection_ranges, &selection_range_count);
            }

            if (state->is_active_view && editor_mode == MODE_NORMAL) {
                secondary_cursor_columns = memory_allocate_uninitialized(temporary_allocator, sizeof(int) * (s64)view_state->extra_cursors.count);

                for (int i = 0; i < view_state->extra_cursors.count; i++) {
                    Cursor_State *extra = &view_state->extra_cursors.data[i];

                    if (extra->y != state->file_row) continue;

                    secondary_cursor_columns[secondary_cursor_count++] = line_byte_to_render_column_with_tab_width(line, extra->x, tab_width);
                }
            }
        }

        int matching_bracket_columns[2];
        int matching_bracket_count = 0;

        if (state->has_matching_bracket) {
            if (state->bracket_source_y == state->file_row) {
                matching_bracket_columns[matching_bracket_count++] = line_byte_to_render_column_with_tab_width(line, state->bracket_source_x, tab_width);
            }

            if (state->bracket_match_y == state->file_row) {
                matching_bracket_columns[matching_bracket_count++] = line_byte_to_render_column_with_tab_width(line, state->bracket_match_x, tab_width);
            }
        }

        render_visible_line_with_cursors(command_buffer, state->start_x + state->gutter_width, y, line, syntax_tokens, column_start, state->text_width, selection_ranges, selection_range_count, secondary_cursor_columns, secondary_cursor_count, matching_bracket_columns, matching_bracket_count, tab_width);

        if (secondary_cursor_count > 0 && state->text_width > 0) {
            int line_end_column = line_byte_to_render_column_with_tab_width(line, line.count, tab_width);
            for (int i = 0; i < secondary_cursor_count; i++) {
                int cursor_column = secondary_cursor_columns[i];

                if (cursor_column < line_end_column) continue;

                if (cursor_column >= column_start && cursor_column < column_start + state->text_width) {
                    push_cstring_command(command_buffer, state->start_x + state->gutter_width + (cursor_column - column_start), y, RENDER_STYLE_SECONDARY_CURSOR, " ");
                } else if (settings.line_wrap && state->wrap_row == state->cached_line_visual_rows - 1 && cursor_column == column_start + state->text_width) {
                    push_cstring_command(command_buffer, state->start_x + state->gutter_width + state->text_width - 1, y, RENDER_STYLE_SECONDARY_CURSOR, " ");
                }
            }
        }

        if (state->show_git_gutter && state->gutter_width >= 2 && state->file_row < active->git.line_marker_count && active->git.line_markers != NULL) {
            u8 marker        = active->git.line_markers[state->file_row];
            int marker_x     = state->start_x + state->gutter_width - 1;
            bool is_last_row = (state->wrap_row >= state->cached_line_visual_rows - 1);

            if (marker & GIT_LINE_FLAG_ADDED) {
                push_cstring_command(command_buffer, marker_x, y, RENDER_STYLE_GIT_ADDED, "\xe2\x96\x8e");
            } else if (marker & GIT_LINE_FLAG_MODIFIED) {
                push_cstring_command(command_buffer, marker_x, y, RENDER_STYLE_GIT_MODIFIED, "\xe2\x96\x8e");
            } else if ((marker & GIT_LINE_FLAG_DELETED_ABOVE) && state->wrap_row == 0) {
                push_cstring_command(command_buffer, marker_x, y, RENDER_STYLE_GIT_DELETED, "\xe2\x96\x94");
            } else if ((marker & GIT_LINE_FLAG_DELETED_BELOW) && is_last_row) {
                push_cstring_command(command_buffer, marker_x, y, RENDER_STYLE_GIT_DELETED, "\xe2\x96\x81");
            }
        }

        if (is_current_line) {
            push_highlight_line_command(command_buffer, state->start_x, y, state->width);
        }

        int line_rows = state->cached_line_visual_rows;

        state->wrap_row += 1;

        if (state->wrap_row >= line_rows) {
            state->file_row     += 1;
            state->wrap_row      = 0;
            state->syntax_state  = state->cached_next_syntax_state;
        }
    }
}

void render_view_status_bar(Draw_Command_Buffer *command_buffer, Buffer *buffer, const View_Buffer_State *view_state, int start_x, int y, int view_width, bool is_active) {
    if (view_width <= 0) return;

    Render_Style style = is_active ? RENDER_STYLE_STATUS_BAR_ACTIVE : RENDER_STYLE_STATUS_BAR_INACTIVE;

    char name_buffer[256];

    format_buffer_display_name(buffer, name_buffer, (int)sizeof(name_buffer));

    int total_lines  = buffer->lines.count;
    int current_line = (total_lines > 0) ? (MIN(MAX(0, view_state->cursor_y), total_lines - 1) + 1) : 0;

    char position_buffer[64];

    int position_length = (view_state->extra_cursors.count > 0)
        ? snprintf(position_buffer, sizeof(position_buffer), "%d cursors  %d/%d", 1 + view_state->extra_cursors.count, current_line, total_lines)
        : snprintf(position_buffer, sizeof(position_buffer), "%d/%d", current_line, total_lines);

    u8 external_state = buffer->deleted_on_disk ? 2 : (buffer->externally_modified ? 1 : 0);

    String filename = string_from_constant_cstring(name_buffer);
    String position = (String) { .data = (u8 *)position_buffer, .count = MIN(position_length, (int)sizeof(position_buffer) - 1) };

    push_status_bar_command(command_buffer, start_x, y, view_width, style, is_active, filename, position, buffer->dirty, external_state);
}

void render_single_editor_view(Draw_Command_Buffer *command_buffer, int view_index, int start_x, int view_width, int content_height, bool is_active) {
    Buffer *buffer                = get_view_buffer(view_index);
    View_Buffer_State *view_state = get_view_buffer_state(view_index);

    if (settings.git_indicators) {
        ensure_buffer_git_diff_up_to_date(buffer);
    }

    View_Draw_State draw_state    = initialize_view_draw_state(buffer, view_state, start_x, view_width, is_active);
    float32 sub_row_offset        = active_renderer_supports_smooth_scroll() ? (float32)view_state->visual_row_fraction : 0.0f;
    int draw_rows                 = (sub_row_offset > 0.0001f) ? (content_height + 1) : content_height;

    push_begin_scroll_region_command_with_gutter(command_buffer, start_x, 0, view_width, content_height, RENDER_STYLE_NORMAL, sub_row_offset, draw_state.gutter_width);

    for (int y = 0; y < draw_rows; y++) {
        render_view_row(command_buffer, &draw_state, y);
    }

    push_end_scroll_region_command(command_buffer);

    if (active_renderer_shows_editor_scrollbars() && view_index >= 0 && view_index < 2 && view_width >= 4 && content_height > 0) {
        float64 current_row = 0.0;
        int total_rows      = 0;

        get_view_vertical_scroll_bounds(buffer, view_state, view_width, &current_row, &total_rows);

        Dialog_Scrollbar_Metrics metrics = compute_dialog_scrollbar_metrics(content_height, total_rows, current_row);

        if (metrics.visible) {
            int track_x = start_x + view_width - 1;

            editor_view_scrollbars[view_index] = (Editor_Scrollbar_Layout) {
                .visible           = true,
                .view_index        = view_index,
                .track_x           = track_x,
                .track_y           = 0,
                .track_height      = content_height,
                .total_rows        = total_rows,
                .thumb_offset_rows = metrics.thumb_offset_rows,
                .thumb_height_rows = metrics.thumb_height_rows,
            };

            push_scrollbar_command(command_buffer, track_x, 0, content_height, RENDER_STYLE_DIALOG_SCROLLBAR, metrics.thumb_offset_rows, metrics.thumb_height_rows, editor_scrollbar_dragging_view == view_index);
        }
    }
}

void render_views(Draw_Command_Buffer *command_buffer) {
    int content_height  = get_view_content_height();
    bool has_status_bar = (window_height >= 2);

    if (views.count >= 2 && window_width >= 3) {
        int left_start_x  = 0;
        int left_width    = 0;
        int right_start_x = 0;
        int right_width   = 0;

        get_view_bounds(0, &left_start_x, &left_width);
        get_view_bounds(1, &right_start_x, &right_width);

        render_single_editor_view(command_buffer, 0, left_start_x, left_width, content_height, current_view == 0);
        render_single_editor_view(command_buffer, 1, right_start_x, right_width, content_height, current_view == 1);

        push_split_divider_command(command_buffer, left_width, 0, window_height, RENDER_STYLE_DIVIDER);

        if (has_status_bar) {
            render_view_status_bar(command_buffer, get_view_buffer(0), get_view_buffer_state(0), left_start_x, content_height, left_width, current_view == 0);
            render_view_status_bar(command_buffer, get_view_buffer(1), get_view_buffer_state(1), right_start_x, content_height, right_width, current_view == 1);
        }

        return;
    }

    render_single_editor_view(command_buffer, current_view, 0, window_width, content_height, true);

    if (has_status_bar) {
        render_view_status_bar(command_buffer, get_current_buffer(), get_current_view_state(), 0, content_height, window_width, true);
    }
}

int get_popup_start_y(void) {
    return window_height / 10;
}

int get_popup_height(void) {
    return (window_height * 80) / 100;
}

int get_popup_width(void) {
    return (window_width * 80) / 100;
}

int get_dialog_width(int minimum_box_width) {
    int preferred_width = get_popup_width();
    int maximum_width   = MAX(minimum_box_width, window_width - 2);

    return MIN(window_width, MIN(maximum_width, MAX(minimum_box_width, preferred_width)));
}

typedef struct confirm_dialog_button_layout {
    int button_row_offset;
    int save_start_x;
    int save_end_x;
    int discard_start_x;
    int discard_end_x;
    int cancel_start_x;
    int cancel_end_x;
} Confirm_Dialog_Button_Layout;

Confirm_Dialog_Button_Layout get_three_button_dialog_layout(int box_width, int first_width, int second_width, int third_width) {
    const int gap    = 4;
    int total_width  = first_width + gap + second_width + gap + third_width;
    int first_offset = MAX(2, (box_width - total_width) / 2);
    int second_start = first_offset + first_width + gap;
    int third_start  = second_start + second_width + gap;

    return (Confirm_Dialog_Button_Layout) {
        .button_row_offset = 6,
        .save_start_x      = first_offset,
        .save_end_x        = first_offset + first_width - 1,
        .discard_start_x   = second_start,
        .discard_end_x     = second_start + second_width - 1,
        .cancel_start_x    = third_start,
        .cancel_end_x      = third_start + third_width - 1,
    };
}

Confirm_Dialog_Button_Layout get_confirm_dialog_button_layout(int box_width) {
    return get_three_button_dialog_layout(box_width, 8, 14, 10);
}

Confirm_Dialog_Button_Layout get_external_change_dialog_button_layout(int box_width, bool deleted_on_disk) {
    if (deleted_on_disk) {
        return get_three_button_dialog_layout(box_width, 12, 11, 10);
    }

    return get_three_button_dialog_layout(box_width, 13, 10, 10);
}

typedef struct two_button_dialog_layout {
    int button_row_offset;
    int confirm_start_x;
    int confirm_end_x;
    int cancel_start_x;
    int cancel_end_x;
} Two_Button_Dialog_Layout;

Two_Button_Dialog_Layout get_overwrite_dialog_button_layout(int box_width) {
    const int first_width  = 13;
    const int second_width = 10;
    const int gap          = 6;
    int total_width        = first_width + gap + second_width;
    int first_offset       = MAX(2, (box_width - total_width) / 2);
    int second_start       = first_offset + first_width + gap;

    return (Two_Button_Dialog_Layout) {
        .button_row_offset = 6,
        .confirm_start_x   = first_offset,
        .confirm_end_x     = first_offset + first_width - 1,
        .cancel_start_x    = second_start,
        .cancel_end_x      = second_start + second_width - 1,
    };
}

typedef struct single_button_dialog_layout {
    int button_row_offset;
    int button_start_x;
    int button_end_x;
} Single_Button_Dialog_Layout;

Single_Button_Dialog_Layout get_error_dialog_button_layout(int box_width) {
    const int button_width = 6;
    int button_start_x     = MAX(2, (box_width - button_width) / 2);

    return (Single_Button_Dialog_Layout) {
        .button_row_offset = 7,
        .button_start_x    = button_start_x,
        .button_end_x      = button_start_x + button_width - 1,
    };
}

void render_centered_text(Draw_Command_Buffer *command_buffer, int start_x, int y, int width, Render_Style style, const char *text) {
    if (!text || width <= 0) return;

    String text_string     = string_from_constant_cstring((char *)text);
    int display_columns    = count_utf8_display_columns(text_string, 0, text_string.count);
    String visible_text    = text_string;
    int visible_columns    = display_columns;

    if (display_columns > width) {
        visible_text = string_new_with_capacity_and_allocator(text_string.count + 1, temporary_allocator);
        append_truncated_utf8_text(&visible_text, text_string, 0, width, &visible_columns);
    }

    int left_padding = MAX(0, (width - visible_columns) / 2);

    push_text_command(command_buffer, start_x + left_padding, y, style, visible_text);
}

int get_list_dialog_header_rows(void) {
    return active_renderer_uses_graphical_widgets() ? 4 : 3;
}

int get_save_as_dialog_header_rows(void) {
    return active_renderer_uses_graphical_widgets() ? 6 : 4;
}

void render_dialog_frame(Draw_Command_Buffer *command_buffer, int start_x, int start_y, int box_width, int box_height, const char *title, const char *right_badge, bool dim_backdrop, bool with_header_separator, bool with_footer_separator) {
    push_dialog_panel_command(command_buffer, start_x, start_y, box_width, box_height, title, right_badge, dim_backdrop, with_footer_separator);

    int header_rows = get_list_dialog_header_rows();

    if (with_header_separator && box_height > header_rows + 1) {
        push_dialog_separator_command(command_buffer, start_x, start_y + header_rows - 1, box_width, RENDER_STYLE_DIALOG_BORDER);
    }

    if (with_footer_separator && box_height >= 5) {
        push_dialog_separator_command(command_buffer, start_x, start_y + box_height - 3, box_width, RENDER_STYLE_DIALOG_BORDER);
    }
}

void render_dialog_scrollbar(Draw_Command_Buffer *command_buffer, int right_border_x, int list_start_y, int viewport_rows, int total_items, float64 scroll_position) {
    Dialog_Scrollbar_Metrics metrics = compute_dialog_scrollbar_metrics(viewport_rows, total_items, scroll_position);

    if (!metrics.visible) return;

    active_dialog_layout.has_scrollbar               = true;
    active_dialog_layout.scrollbar_x                 = right_border_x;
    active_dialog_layout.scrollbar_thumb_offset_rows = metrics.thumb_offset_rows;
    active_dialog_layout.scrollbar_thumb_height_rows = metrics.thumb_height_rows;

    push_scrollbar_command(command_buffer, right_border_x, list_start_y, viewport_rows, RENDER_STYLE_DIALOG_SCROLLBAR, metrics.thumb_offset_rows, metrics.thumb_height_rows, dialog_scrollbar_dragging);
}

int compute_match_preview_start(String line, int match_x, int query_length, int preview_available) {
    if (line.count <= 0 || preview_available <= 0) return 0;

    int clamped_match_x = MIN(MAX(0, match_x), line.count);
    int preview_start   = 0;

    while (preview_start < clamped_match_x && (line.data[preview_start] == ' ' || line.data[preview_start] == '\t')) {
        preview_start += 1;
    }

    int clamped_query_length = MAX(0, query_length);
    int match_end            = MIN(line.count, clamped_match_x + clamped_query_length);
    int columns_to_match_end = count_utf8_display_columns(line, preview_start, match_end);

    while (columns_to_match_end > preview_available && preview_start < clamped_match_x) {
        int span = utf8_character_byte_count(line, preview_start);

        if (span <= 0) break;

        int character_width   = utf8_character_display_width(line, preview_start, span);
        preview_start        += span;
        columns_to_match_end -= character_width;
    }

    return preview_start;
}

int count_decimal_digits(int number) {
    int value  = (number < 0) ? -number : number;
    int digits = 1;

    while (value >= 10) {
        value  /= 10;
        digits += 1;
    }

    return digits;
}

int compute_maximum_search_location_width(int usable_width, int column_gap) {
    if (usable_width <= column_gap) {
        return MAX(0, usable_width);
    }

    int available = usable_width - column_gap;

    return MAX(1, (available * 2) / 5);
}

String format_aligned_search_location(String file_label, int line_number, int maximum_columns) {
    if (maximum_columns <= 0) {
        return (String) { 0 };
    }

    char line_suffix[32];

    int line_suffix_length = clamp_snprintf_length(snprintf(line_suffix, sizeof(line_suffix), ":%d", line_number), (int)sizeof(line_suffix));
    int file_columns       = count_utf8_display_columns(file_label, 0, file_label.count);

    if (file_columns + line_suffix_length <= maximum_columns) {
        String output = string_new_with_capacity_and_allocator(file_label.count + line_suffix_length + 1, temporary_allocator);

        string_append(&output, file_label);
        string_append_bytes(&output, line_suffix, line_suffix_length);

        return output;
    }

    if (maximum_columns > line_suffix_length + 3) {
        int tail_columns = maximum_columns - line_suffix_length - 3;
        int skip_columns = file_columns - tail_columns;
        int byte_index   = 0;
        int skipped      = 0;

        while (byte_index < file_label.count && skipped < skip_columns) {
            int span = utf8_character_byte_count(file_label, byte_index);

            if (span <= 0) break;

            int character_width  = utf8_character_display_width(file_label, byte_index, span);
            byte_index          += span;
            skipped             += character_width;
        }

        int written_tail = 0;
        String output    = string_new_with_capacity_and_allocator(maximum_columns * 4 + 8, temporary_allocator);

        string_append_cstring(&output, "...");
        append_truncated_utf8_text(&output, file_label, byte_index, tail_columns, &written_tail);
        string_append_bytes(&output, line_suffix, line_suffix_length);

        return output;
    }

    String combined = string_new_with_capacity_and_allocator(file_label.count + line_suffix_length + 1, temporary_allocator);

    string_append(&combined, file_label);
    string_append_bytes(&combined, line_suffix, line_suffix_length);

    int written_columns = 0;
    String output       = string_new_with_capacity_and_allocator(maximum_columns * 4 + 8, temporary_allocator);

    append_truncated_utf8_text(&output, combined, 0, maximum_columns, &written_columns);

    return output;
}

void render_dialog_line_preview(Draw_Command_Buffer *command_buffer, int start_x, int y, String line, int preview_start, int maximum_columns, const Syntax_Definition *syntax, Syntax_Line_State syntax_state, Render_Style row_style) {
    if (maximum_columns <= 0 || line.count <= 0) return;

    int byte_index = MAX(0, preview_start);

    if (byte_index >= line.count) return;

    u8 *syntax_tokens = NULL;

    if (syntax != NULL) {
        syntax_tokens = memory_allocate_uninitialized(temporary_allocator, (s64)line.count);
        syntax_highlight_line(syntax, line, syntax_state, syntax_tokens);
    }

    int written            = 0;
    int run_start_column   = 0;
    Render_Style run_style = row_style;
    String run_text        = string_new_with_capacity_and_allocator(maximum_columns * 4 + 8, temporary_allocator);

    while (byte_index < line.count) {
        int span = utf8_character_byte_count(line, byte_index);

        if (span <= 0) break;

        int character_width = utf8_character_display_width(line, byte_index, span);

        if (character_width == 0) {
            if (written > 0) {
                string_append_bytes(&run_text, line.data + byte_index, span);
            }

            byte_index += span;
            continue;
        }

        if (written + character_width > maximum_columns) {
            break;
        }

        Render_Style cell_style = row_style;

        if (syntax_tokens != NULL) {
            Syntax_Token token = (Syntax_Token)syntax_tokens[byte_index];
            cell_style = (token == SYNTAX_TOKEN_NORMAL) ? RENDER_STYLE_DIALOG_BACKGROUND : render_style_for_syntax_token(token);
        }

        if (run_text.count > 0 && cell_style != run_style) {
            if (syntax_tokens != NULL) {
                push_text_with_background_command(command_buffer, start_x + run_start_column, y, run_style, row_style, run_text);
            } else {
                push_text_command(command_buffer, start_x + run_start_column, y, run_style, run_text);
            }

            run_text.count = 0;
        }

        if (run_text.count == 0) {
            run_start_column = written;
            run_style        = cell_style;
        }

        if (span == 1 && (line.data[byte_index] < 32 || line.data[byte_index] == 127)) {
            string_append_byte(&run_text, ' ');
        } else {
            string_append_bytes(&run_text, line.data + byte_index, span);
        }

        byte_index += span;
        written    += character_width;
    }

    if (run_text.count > 0) {
        if (syntax_tokens != NULL) {
            push_text_with_background_command(command_buffer, start_x + run_start_column, y, run_style, row_style, run_text);
        } else {
            push_text_command(command_buffer, start_x + run_start_column, y, run_style, run_text);
        }
    }
}

void render_confirm_dialog(Draw_Command_Buffer *command_buffer, const char *prompt, const char *compact_prompt, bool show_unsaved_count) {
    const int box_width   = 58;
    const int box_height  = 8;
    const int inner_width = box_width - 2;
    int start_y           = get_popup_start_y();
    Buffer *active        = get_current_buffer();

    char name_buffer[64];

    format_buffer_display_name(active, name_buffer, (int)sizeof(name_buffer));

    if (window_width < box_width || start_y + box_height > window_height) {
        int y = MAX(0, window_height / 2);

        char bar_buffer[256];

        int bar_length = clamp_snprintf_length(snprintf(bar_buffer, sizeof(bar_buffer), " %s %s [s]Save [d]Discard [c]Cancel ", compact_prompt, name_buffer), (int)sizeof(bar_buffer));

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_text_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)bar_buffer, .count = MIN(bar_length, window_width) });

        return;
    }

    char subtitle[128];

    int dirty_count = show_unsaved_count ? count_dirty_buffers_for_quit() : 0;

    if (show_unsaved_count && dirty_count > 1) {
        snprintf(subtitle, sizeof(subtitle), "%s (%d unsaved)", name_buffer, dirty_count);
    } else {
        snprintf(subtitle, sizeof(subtitle), "%s", name_buffer);
    }

    int start_x = (window_width - box_width) / 2;

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, "Unsaved Changes", NULL, true, false, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, 0, 0, 0, 0.0);

    render_centered_text(command_buffer, start_x + 1, start_y + 2, inner_width, RENDER_STYLE_DIALOG_TITLE, prompt);
    render_centered_text(command_buffer, start_x + 1, start_y + 3, inner_width, RENDER_STYLE_DIALOG_MUTED, subtitle);

    Confirm_Dialog_Button_Layout button_layout = get_confirm_dialog_button_layout(box_width);
    int button_y                               = start_y + button_layout.button_row_offset;

    push_dialog_button_command(command_buffer, start_x + button_layout.save_start_x, button_y, button_layout.save_end_x - button_layout.save_start_x + 1, "Save", quit_dialog_choice == QUIT_CHOICE_SAVE);
    push_dialog_button_command(command_buffer, start_x + button_layout.discard_start_x, button_y, button_layout.discard_end_x - button_layout.discard_start_x + 1, "Don't Save", quit_dialog_choice == QUIT_CHOICE_DISCARD);
    push_dialog_button_command(command_buffer, start_x + button_layout.cancel_start_x, button_y, button_layout.cancel_end_x - button_layout.cancel_start_x + 1, "Cancel", quit_dialog_choice == QUIT_CHOICE_CANCEL);
}

void render_quit_dialog(Draw_Command_Buffer *command_buffer) {
    render_confirm_dialog(command_buffer, "Save changes before quitting?", "Save?", true);
}

void render_confirm_open_folder_dialog(Draw_Command_Buffer *command_buffer) {
    render_confirm_dialog(command_buffer, "Save changes before opening folder?", "Save?", true);
}

void render_close_buffer_dialog(Draw_Command_Buffer *command_buffer) {
    render_confirm_dialog(command_buffer, "Save changes before closing?", "Save before closing?", false);
}

void render_external_change_dialog(Draw_Command_Buffer *command_buffer) {
    const int box_width   = 62;
    const int box_height  = 8;
    const int inner_width = box_width - 2;
    int start_y           = get_popup_start_y();
    Buffer *active        = get_current_buffer();
    bool deleted          = active->deleted_on_disk;

    char name_buffer[64];

    format_buffer_display_name(active, name_buffer, (int)sizeof(name_buffer));

    const char *title           = deleted ? "File Deleted on Disk" : "File Changed on Disk";
    const char *prompt          = deleted ? "File was deleted outside the editor." : "File was modified outside the editor.";
    const char *compact_prompt  = deleted ? "Deleted on disk:" : "Changed on disk:";
    const char *compact_actions = deleted ? "[o]Recreate [s]Save As [c]Cancel" : "[o]Overwrite [r]Reload [c]Cancel";
    const char *first_button    = deleted ? "Recreate" : "Overwrite";
    const char *second_button   = deleted ? "Save As" : "Reload";
    const char *third_button    = "Cancel";

    if (window_width < box_width || start_y + box_height > window_height) {
        int y = MAX(0, window_height / 2);

        char bar_buffer[256];

        int bar_length = clamp_snprintf_length(snprintf(bar_buffer, sizeof(bar_buffer), " %s %s %s ", compact_prompt, name_buffer, compact_actions), (int)sizeof(bar_buffer));

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_text_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)bar_buffer, .count = MIN(bar_length, window_width) });

        return;
    }

    int start_x = (window_width - box_width) / 2;

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, title, NULL, true, false, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, 0, 0, 0, 0.0);

    render_centered_text(command_buffer, start_x + 1, start_y + 2, inner_width, RENDER_STYLE_DIALOG_TITLE, prompt);
    render_centered_text(command_buffer, start_x + 1, start_y + 3, inner_width, RENDER_STYLE_DIALOG_MUTED, name_buffer);

    Confirm_Dialog_Button_Layout button_layout = get_external_change_dialog_button_layout(box_width, deleted);
    int button_y                               = start_y + button_layout.button_row_offset;

    push_dialog_button_command(command_buffer, start_x + button_layout.save_start_x, button_y, button_layout.save_end_x - button_layout.save_start_x + 1, first_button, external_change_dialog_choice == EXTERNAL_CHANGE_CHOICE_OVERWRITE);
    push_dialog_button_command(command_buffer, start_x + button_layout.discard_start_x, button_y, button_layout.discard_end_x - button_layout.discard_start_x + 1, second_button, external_change_dialog_choice == EXTERNAL_CHANGE_CHOICE_SECONDARY);
    push_dialog_button_command(command_buffer, start_x + button_layout.cancel_start_x, button_y, button_layout.cancel_end_x - button_layout.cancel_start_x + 1, third_button, external_change_dialog_choice == EXTERNAL_CHANGE_CHOICE_CANCEL);
}

void render_confirm_overwrite_dialog(Draw_Command_Buffer *command_buffer) {
    const int box_width   = 62;
    const int box_height  = 8;
    const int inner_width = box_width - 2;
    int start_y           = get_popup_start_y();
    char *display_path    = to_cstring_with_allocator(save_as_pending_overwrite_path, temporary_allocator);

    if (window_width < box_width || start_y + box_height > window_height) {
        int y = MAX(0, window_height / 2);

        char bar_buffer[256];

        int bar_length = clamp_snprintf_length(snprintf(bar_buffer, sizeof(bar_buffer), " Overwrite %s? [o]Overwrite [c]Cancel ", display_path), (int)sizeof(bar_buffer));

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_text_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)bar_buffer, .count = MIN(bar_length, window_width) });

        return;
    }

    int start_x = (window_width - box_width) / 2;

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, "File Exists", NULL, true, false, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, 0, 0, 0, 0.0);

    render_centered_text(command_buffer, start_x + 1, start_y + 2, inner_width, RENDER_STYLE_DIALOG_TITLE, "File already exists. Overwrite it?");
    render_centered_text(command_buffer, start_x + 1, start_y + 3, inner_width, RENDER_STYLE_DIALOG_MUTED, display_path);

    Two_Button_Dialog_Layout button_layout = get_overwrite_dialog_button_layout(box_width);
    int button_y                           = start_y + button_layout.button_row_offset;

    push_dialog_button_command(command_buffer, start_x + button_layout.confirm_start_x, button_y, button_layout.confirm_end_x - button_layout.confirm_start_x + 1, "Overwrite", overwrite_dialog_choice == OVERWRITE_CHOICE_OVERWRITE);
    push_dialog_button_command(command_buffer, start_x + button_layout.cancel_start_x, button_y, button_layout.cancel_end_x - button_layout.cancel_start_x + 1, "Cancel", overwrite_dialog_choice == OVERWRITE_CHOICE_CANCEL);
}

void render_error_dialog(Draw_Command_Buffer *command_buffer) {
    const int box_width   = 62;
    const int box_height  = 9;
    const int inner_width = box_width - 2;
    int start_y           = get_popup_start_y();

    if (window_width < box_width || start_y + box_height > window_height) {
        int y = MAX(0, window_height / 2);

        char bar_buffer[256];

        int bar_length = clamp_snprintf_length(snprintf(bar_buffer, sizeof(bar_buffer), " %s: %s (%s) [Enter]OK ", error_dialog_title, error_dialog_target, error_dialog_detail), (int)sizeof(bar_buffer));

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_text_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)bar_buffer, .count = MIN(bar_length, window_width) });

        return;
    }

    int start_x = (window_width - box_width) / 2;

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, error_dialog_title, NULL, true, false, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, 0, 0, 0, 0.0);

    render_centered_text(command_buffer, start_x + 1, start_y + 2, inner_width, RENDER_STYLE_DIALOG_TITLE, error_dialog_message);
    render_centered_text(command_buffer, start_x + 1, start_y + 3, inner_width, RENDER_STYLE_DIALOG_MUTED, error_dialog_target);
    render_centered_text(command_buffer, start_x + 1, start_y + 4, inner_width, RENDER_STYLE_DIALOG_TITLE, error_dialog_detail);

    Single_Button_Dialog_Layout button_layout = get_error_dialog_button_layout(box_width);
    int button_y                              = start_y + button_layout.button_row_offset;

    push_dialog_button_command(command_buffer, start_x + button_layout.button_start_x, button_y, button_layout.button_end_x - button_layout.button_start_x + 1, "OK", true);
}

typedef struct buffer_info_row {
    const char *label;
    const char *value;
    bool emphasize;
    bool left_truncate;
} Buffer_Info_Row;

void render_buffer_info_dialog(Draw_Command_Buffer *command_buffer) {
    Buffer_Info_Row rows[20];
    int row_count = 0;

    rows[row_count++] = (Buffer_Info_Row) { "Path", buffer_info_snapshot.full_path, true, true };

    if (buffer_info_snapshot.has_symlink_target) {
        rows[row_count++] = (Buffer_Info_Row) { "Target", buffer_info_snapshot.symlink_target, false, true };
    }

    rows[row_count++] = (Buffer_Info_Row) { "Status",       buffer_info_snapshot.status_text,       false, false };

    if (buffer_info_snapshot.has_git) {
        rows[row_count++] = (Buffer_Info_Row) { "Git", buffer_info_snapshot.git_text, false, false };
    }
    rows[row_count++] = (Buffer_Info_Row) { "Size",         buffer_info_snapshot.size_text,         false, false };

    if (buffer_info_snapshot.has_modified_time) {
        rows[row_count++] = (Buffer_Info_Row) { "Modified", buffer_info_snapshot.modified_time_text, false, false };
    }

    rows[row_count++] = (Buffer_Info_Row) { "Language",     buffer_info_snapshot.language_name,     false, false };
    rows[row_count++] = (Buffer_Info_Row) { "Indentation",  buffer_info_snapshot.indentation_text,  false, false };
    rows[row_count++] = (Buffer_Info_Row) { "Line Endings", buffer_info_snapshot.line_ending_text,  false, false };
    rows[row_count++] = (Buffer_Info_Row) { "Encoding",     buffer_info_snapshot.encoding_text,     false, false };
    rows[row_count++] = (Buffer_Info_Row) { "Statistics",   buffer_info_snapshot.statistics_text,   false, false };

    if (buffer_info_snapshot.has_selection) {
        rows[row_count++] = (Buffer_Info_Row) { "Selection", buffer_info_snapshot.selection_text,   false, false };
    }

    rows[row_count++] = (Buffer_Info_Row) { "Cursor",       buffer_info_snapshot.cursor_text,       false, false };
    rows[row_count++] = (Buffer_Info_Row) { "Character",    buffer_info_snapshot.character_text,    false, false };
    rows[row_count++] = (Buffer_Info_Row) { "History",      buffer_info_snapshot.history_text,      false, false };

    const int minimum_box_width = 44;
    int box_width               = get_dialog_width(minimum_box_width);
    int box_height              = row_count + 5;
    int inner_width             = box_width - 2;
    int start_y                 = MAX(0, (window_height - box_height) / 2);

    if (window_width < minimum_box_width || box_height > window_height) {
        int y = MAX(0, window_height / 2);

        char bar_buffer[256];

        int bar_length = clamp_snprintf_length(snprintf(bar_buffer, sizeof(bar_buffer), " %s | %s | %s | %s [Esc] ", buffer_info_snapshot.display_name, buffer_info_snapshot.language_name, buffer_info_snapshot.line_ending_text, buffer_info_snapshot.encoding_text), (int)sizeof(bar_buffer));

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_text_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)bar_buffer, .count = MIN(bar_length, window_width) });

        return;
    }

    int start_x            = (window_width - box_width) / 2;
    const int label_width  = 14;
    int value_width        = MAX(4, inner_width - label_width - 4);

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, "Buffer Info", buffer_info_snapshot.language_name, true, false, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, 0, 0, 0, 0.0);

    for (int row = 0; row < row_count; row++) {
        int y                    = start_y + 2 + row;
        Render_Style value_style = rows[row].emphasize ? RENDER_STYLE_DIALOG_TITLE : RENDER_STYLE_DIALOG_BACKGROUND;

        push_cstring_command(command_buffer, start_x + 3, y, RENDER_STYLE_DIALOG_MUTED, rows[row].label);

        String value_string = string_from_constant_cstring((char *)rows[row].value);
        int total_columns   = count_utf8_display_columns(value_string, 0, value_string.count);

        if (total_columns <= value_width) {
            push_text_command(command_buffer, start_x + 3 + label_width, y, value_style, value_string);
        } else if (rows[row].left_truncate && value_width >= 4) {
            int remaining_columns = total_columns;
            int start_byte        = 0;

            while (start_byte < value_string.count && remaining_columns > value_width - 3) {
                int span = utf8_character_byte_count(value_string, start_byte);

                if (span <= 0) break;

                remaining_columns -= utf8_character_display_width(value_string, start_byte, span);
                start_byte        += span;
            }

            String truncated = string_new_with_capacity_and_allocator(value_string.count - start_byte + 4, temporary_allocator);

            string_append_cstring(&truncated, "...");
            string_append_bytes(&truncated, value_string.data + start_byte, value_string.count - start_byte);
            push_temporary_text_command(command_buffer, start_x + 3 + label_width, y, value_style, truncated);
        } else {
            int written_columns = 0;
            String truncated    = string_new_with_capacity_and_allocator(value_string.count + 1, temporary_allocator);

            append_truncated_utf8_text(&truncated, value_string, 0, value_width, &written_columns);
            push_temporary_text_command(command_buffer, start_x + 3 + label_width, y, value_style, truncated);
        }
    }

    int footer_y = start_y + box_height - 2;

    if (buffer_info_snapshot.copied_feedback) {
        render_centered_text(command_buffer, start_x + 1, footer_y, inner_width, RENDER_STYLE_DIALOG_TITLE, "Path copied to clipboard   Esc: Close");
    } else if (buffer_info_snapshot.has_path) {
#if defined(__APPLE__)
        render_centered_text(command_buffer, start_x + 1, footer_y, inner_width, RENDER_STYLE_DIALOG_MUTED, "Cmd+C: Copy Path   Esc: Close");
#else
        render_centered_text(command_buffer, start_x + 1, footer_y, inner_width, RENDER_STYLE_DIALOG_MUTED, "Ctrl+C: Copy Path   Esc: Close");
#endif
    } else {
        render_centered_text(command_buffer, start_x + 1, footer_y, inner_width, RENDER_STYLE_DIALOG_MUTED, "Esc: Close");
    }
}

void render_text_input_content(Draw_Command_Buffer *command_buffer, int start_x, int y, int available_width, Render_Style text_style, const Text_Input *input, int *output_cursor_offset_x) {
    if (available_width <= 0 || !input || !input->text) {
        if (output_cursor_offset_x != NULL) {
            *output_cursor_offset_x = 0;
        }

        return;
    }

    String text             = *input->text;
    int cursor_x            = MIN(MAX(0, input->cursor_x), text.count);
    int cursor_columns      = count_utf8_display_columns(text, 0, cursor_x);
    int view_start_columns  = MAX(0, cursor_columns - available_width);

    int view_start_byte = 0;
    int skipped_columns = 0;

    while (view_start_byte < text.count && skipped_columns < view_start_columns) {
        int span = utf8_character_byte_count(text, view_start_byte);

        if (span <= 0) break;

        int character_width = utf8_character_display_width(text, view_start_byte, span);

        view_start_byte += span;
        skipped_columns += character_width;
    }

    while (view_start_byte < text.count) {
        int span = utf8_character_byte_count(text, view_start_byte);

        if (span <= 0 || utf8_character_display_width(text, view_start_byte, span) != 0) break;

        view_start_byte += span;
    }

    int visible_end_byte = view_start_byte;
    int visible_columns  = 0;

    while (visible_end_byte < text.count) {
        int span = utf8_character_byte_count(text, visible_end_byte);

        if (span <= 0) break;

        int character_width = utf8_character_display_width(text, visible_end_byte, span);

        if (character_width > 0 && visible_columns + character_width > available_width) {
            break;
        }

        visible_end_byte += span;
        visible_columns  += character_width;
    }

    int visible_byte_length = visible_end_byte - view_start_byte;

    if (visible_byte_length > 0) {
        String sanitized = string_new_with_capacity_and_allocator(visible_byte_length + 1, temporary_allocator);
        int byte_index   = view_start_byte;

        while (byte_index < visible_end_byte) {
            int span = utf8_character_byte_count(text, byte_index);

            if (span <= 0) break;
            if (span == 1 && (text.data[byte_index] < 32 || text.data[byte_index] == 127)) {
                string_append_byte(&sanitized, ' ');
            } else {
                string_append_bytes(&sanitized, text.data + byte_index, span);
            }

            byte_index += span;
        }

        if (input->has_selection) {
            int selection_start = 0;
            int selection_end   = 0;

            text_input_get_selection_range(input, &selection_start, &selection_end);

            int clamped_start        = MIN(MAX(selection_start, view_start_byte), visible_end_byte);
            int clamped_end          = MIN(MAX(selection_end, view_start_byte), visible_end_byte);
            int clamped_start_offset = clamped_start - view_start_byte;
            int clamped_end_offset   = clamped_end - view_start_byte;

            if (clamped_end_offset > clamped_start_offset) {
                int start_col = count_utf8_display_columns(text, view_start_byte, clamped_start);
                int end_col   = count_utf8_display_columns(text, view_start_byte, clamped_end);

                if (clamped_start_offset > 0) {
                    push_temporary_text_command(command_buffer, start_x, y, text_style, slice(sanitized, 0, clamped_start_offset));
                }

                push_temporary_text_command(command_buffer, start_x + start_col, y, RENDER_STYLE_SELECTION, slice(sanitized, clamped_start_offset, clamped_end_offset - clamped_start_offset));

                if (clamped_end_offset < sanitized.count) {
                    push_temporary_text_command(command_buffer, start_x + end_col, y, text_style, slice(sanitized, clamped_end_offset, sanitized.count - clamped_end_offset));
                }
            } else {
                push_temporary_text_command(command_buffer, start_x, y, text_style, sanitized);
            }
        } else {
            push_temporary_text_command(command_buffer, start_x, y, text_style, sanitized);
        }
    }

    if (output_cursor_offset_x != NULL) {
        *output_cursor_offset_x = MIN(MAX(0, cursor_columns - skipped_columns), available_width);
    }
}

void render_dialog_query_header(Draw_Command_Buffer *command_buffer, int start_x, int y, int available_width, int trailing_padding, Render_Style prefix_style, Render_Style text_style, const char *prefix, const char *placeholder, const Text_Input *input, int *output_cursor_x, int *output_cursor_y) {
    String prefix_string = string_from_constant_cstring((char *)prefix);
    int prefix_columns   = count_utf8_display_columns(prefix_string, 0, prefix_string.count);
    int available        = MAX((trailing_padding > 0) ? 1 : 0, available_width - prefix_columns - trailing_padding);

    push_cstring_command(command_buffer, start_x, y, prefix_style, prefix);

    if (input->text->count == 0) {
        if (placeholder != NULL && placeholder[0] != '\0' && available > 0) {
            String placeholder_string = string_from_constant_cstring((char *)placeholder);
            int written_columns       = 0;
            String visible_holder     = string_new_with_capacity_and_allocator(placeholder_string.count + 1, temporary_allocator);

            append_truncated_utf8_text(&visible_holder, placeholder_string, 0, available, &written_columns);
            push_temporary_text_command(command_buffer, start_x + prefix_columns, y, RENDER_STYLE_DIALOG_MUTED, visible_holder);
        }

        *output_cursor_y = y;
        *output_cursor_x = MIN(MAX(0, window_width - 1), start_x + prefix_columns);

        return;
    }

    int cursor_offset_x = 0;
    render_text_input_content(command_buffer, start_x + prefix_columns, y, available, text_style, input, &cursor_offset_x);

    *output_cursor_y = y;
    *output_cursor_x = MIN(MAX(0, window_width - 1), start_x + prefix_columns + cursor_offset_x);
}

typedef struct list_dialog_geometry {
    int start_x;
    int start_y;
    int box_width;
    int box_height;
    int inner_width;
    int list_start_y;
    int viewport_rows;
    int first_item_index;
    int draw_row_count;
    float32 sub_row_offset;
} List_Dialog_Geometry;

void clamp_list_dialog_scroll(int *selected_index, Dialog_Scroll_State *scroll_state, int item_count, int viewport_rows, bool preserve_negative_selection) {
    if (item_count <= 0) {
        if (!preserve_negative_selection) {
            *selected_index = 0;
        }

        dialog_scroll_reset(scroll_state);

        return;
    }

    float64 maximum_scroll_position = (float64)MAX(0, item_count - viewport_rows);

    if (*selected_index >= 0 || !preserve_negative_selection) {
        *selected_index = MIN(MAX(0, *selected_index), item_count - 1);

        if (!scroll_state->manual_scroll) {
            if ((float64)(*selected_index) < scroll_state->position) {
                scroll_state->position = (float64)(*selected_index);
            } else if ((float64)(*selected_index + 1) > scroll_state->position + (float64)viewport_rows) {
                scroll_state->position = (float64)(*selected_index + 1 - viewport_rows);
            }

            scroll_state->target_position = scroll_state->position;
            scroll_state->animating       = false;
        }
    }

    scroll_state->position        = MIN(MAX(0.0, scroll_state->position), maximum_scroll_position);
    scroll_state->target_position = MIN(MAX(0.0, scroll_state->target_position), maximum_scroll_position);

    if (!active_renderer_supports_smooth_scroll()) {
        float64 quantized_position = (float64)(int)(scroll_state->position + 0.5);

        scroll_state->position        = MIN(MAX(0.0, quantized_position), maximum_scroll_position);
        scroll_state->target_position = scroll_state->position;
        scroll_state->animating       = false;
    }
}

void compute_list_dialog_draw_window(float64 scroll_position, int item_count, int viewport_rows, int *output_first_item_index, int *output_draw_row_count, float32 *output_sub_row_offset) {
    if (item_count <= 0 || viewport_rows <= 0) {
        *output_first_item_index = 0;
        *output_draw_row_count   = 0;
        *output_sub_row_offset   = 0.0f;

        return;
    }

    int maximum_first_index  = MAX(0, item_count - viewport_rows);
    float64 clamped_position = MIN(MAX(0.0, scroll_position), (float64)maximum_first_index);
    int first_item_index     = (int)clamped_position;
    float32 sub_row_offset   = (float32)(clamped_position - (float64)first_item_index);

    if (sub_row_offset < 0.0005f) {
        sub_row_offset = 0.0f;
    } else if (sub_row_offset > 0.9995f && first_item_index + 1 <= maximum_first_index) {
        first_item_index += 1;
        sub_row_offset    = 0.0f;
    }

    int rows_needed    = viewport_rows + ((sub_row_offset > 0.0f) ? 1 : 0);
    int draw_row_count = MIN(item_count - first_item_index, rows_needed);

    *output_first_item_index = first_item_index;
    *output_draw_row_count   = MAX(0, draw_row_count);
    *output_sub_row_offset   = sub_row_offset;
}

bool begin_list_dialog_frame(Draw_Command_Buffer *command_buffer, const char *title, const char *badge, const char *compact_prefix, const char *compact_status, const char *placeholder, Text_Input *input, int displayed_item_count, int *selected_index, Dialog_Scroll_State *scroll_state, bool format_count_badge, List_Dialog_Geometry *output_geometry, int *output_cursor_x, int *output_cursor_y) {
    const int minimum_box_width = 48;
    int start_y                 = get_popup_start_y();
    int box_height              = get_popup_height();
    int header_rows             = get_list_dialog_header_rows();
    int maximum_visible_rows    = MAX(1, box_height - header_rows - 3);

    clamp_list_dialog_scroll(selected_index, scroll_state, displayed_item_count, maximum_visible_rows, false);

    if (window_width < minimum_box_width || box_height < header_rows + 4 || start_y + box_height > window_height) {
        int y             = MAX(0, window_height / 2);
        int status_length = (compact_status != NULL) ? (int)strlen(compact_status) : 0;

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        render_dialog_query_header(command_buffer, 0, y, window_width, status_length, RENDER_STYLE_INVERTED, RENDER_STYLE_INVERTED, compact_prefix, NULL, input, output_cursor_x, output_cursor_y);

        if (status_length > 0 && window_width >= status_length) {
            push_text_command(command_buffer, window_width - status_length, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)compact_status, .count = status_length });
        }

        return false;
    }

    int first_item_index   = 0;
    int draw_row_count     = 0;
    float32 sub_row_offset = 0.0f;

    compute_list_dialog_draw_window(scroll_state->position, displayed_item_count, maximum_visible_rows, &first_item_index, &draw_row_count, &sub_row_offset);

    int box_width    = get_dialog_width(minimum_box_width);
    int start_x      = (window_width - box_width) / 2;
    int inner_width  = box_width - 2;
    int list_start_y = start_y + header_rows;

    char count_badge[32];

    const char *resolved_badge = badge;

    if (format_count_badge) {
        if (displayed_item_count > 0) {
            snprintf(count_badge, sizeof(count_badge), "%d/%d", *selected_index + 1, displayed_item_count);
        } else {
            snprintf(count_badge, sizeof(count_badge), "0");
        }

        resolved_badge = count_badge;
    }

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, title, resolved_badge, true, true, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, list_start_y, maximum_visible_rows, displayed_item_count, scroll_state->position);
    push_dialog_input_field_command(command_buffer, start_x + 1, start_y + 1, inner_width, true, false);
    render_dialog_query_header(command_buffer, start_x + 1, start_y + 1, inner_width, 2, RENDER_STYLE_DIALOG_TITLE, RENDER_STYLE_DIALOG_BACKGROUND, "  > ", placeholder, input, output_cursor_x, output_cursor_y);

    *output_geometry = (List_Dialog_Geometry) {
        .start_x          = start_x,
        .start_y          = start_y,
        .box_width        = box_width,
        .box_height       = box_height,
        .inner_width      = inner_width,
        .list_start_y     = list_start_y,
        .viewport_rows    = maximum_visible_rows,
        .first_item_index = first_item_index,
        .draw_row_count   = draw_row_count,
        .sub_row_offset   = sub_row_offset,
    };

    return true;
}

int compute_display_path_basename_start(String path) {
    int effective_length = path.count;

    while (effective_length > 0 && (path.data[effective_length - 1] == '/' || path.data[effective_length - 1] == '\\')) {
        effective_length -= 1;
    }

    if (effective_length == 0) return 0;
    if (effective_length == 1 && path.data[0] == '.') return 0;

    for (int i = effective_length - 1; i >= 0; i--) {
        if (path.data[i] == '/' || path.data[i] == '\\') {
            return i + 1;
        }
    }

    return 0;
}

void render_fuzzy_styled_segments(Draw_Command_Buffer *command_buffer, int start_x, int y, int maximum_columns, String text, int basename_start, Render_Style directory_style, Render_Style filename_style, Render_Style highlight_style, Render_Style background_style, const Fuzzy_Match_Positions *positions) {
    if (text.count <= 0 || maximum_columns <= 0) return;

    int byte_index          = 0;
    int column_offset       = 0;
    int run_start_byte      = -1;
    int run_start_x         = start_x;
    Render_Style run_style  = filename_style;
    bool has_previous_style = false;

    while (byte_index < text.count) {
        int span = utf8_character_byte_count(text, byte_index);

        if (span <= 0) {
            span = 1;
        }

        int character_width = utf8_character_display_width(text, byte_index, span);

        if (character_width > 0 && column_offset + character_width > maximum_columns) {
            break;
        }

        Render_Style character_style = run_style;

        if (character_width > 0 || !has_previous_style) {
            if (positions != NULL && fuzzy_match_positions_contains(positions, byte_index)) {
                character_style = highlight_style;
            } else if (byte_index < basename_start) {
                character_style = directory_style;
            } else {
                character_style = filename_style;
            }

            has_previous_style = true;
        }

        if (run_start_byte < 0) {
            run_start_byte = byte_index;
            run_start_x    = start_x + column_offset;
            run_style      = character_style;
        } else if (character_style != run_style) {
            String segment = string_new_with_capacity_and_allocator(byte_index - run_start_byte + 1, temporary_allocator);
            string_append_bytes(&segment, text.data + run_start_byte, byte_index - run_start_byte);
            push_temporary_text_with_background_command(command_buffer, run_start_x, y, run_style, background_style, segment);

            run_start_byte = byte_index;
            run_start_x    = start_x + column_offset;
            run_style      = character_style;
        }

        byte_index    += span;
        column_offset += character_width;
    }

    if (run_start_byte >= 0 && byte_index > run_start_byte) {
        String segment = string_new_with_capacity_and_allocator(byte_index - run_start_byte + 1, temporary_allocator);
        string_append_bytes(&segment, text.data + run_start_byte, byte_index - run_start_byte);
        push_temporary_text_with_background_command(command_buffer, run_start_x, y, run_style, background_style, segment);
    }
}

void render_fuzzy_highlighted_text(Draw_Command_Buffer *command_buffer, int start_x, int y, int maximum_columns, String text, Render_Style normal_style, Render_Style highlight_style, Render_Style background_style, const Fuzzy_Match_Positions *positions) {
    render_fuzzy_styled_segments(command_buffer, start_x, y, maximum_columns, text, 0, normal_style, normal_style, highlight_style, background_style, positions);
}

void render_fuzzy_highlighted_file_path(Draw_Command_Buffer *command_buffer, int start_x, int y, int maximum_columns, String path, Render_Style directory_style, Render_Style filename_style, Render_Style highlight_style, Render_Style background_style, const Fuzzy_Match_Positions *positions) {
    int basename_start = compute_display_path_basename_start(path);
    render_fuzzy_styled_segments(command_buffer, start_x, y, maximum_columns, path, basename_start, directory_style, filename_style, highlight_style, background_style, positions);
}

void render_buffer_list_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    if (buffer_dialog_entries.count == 0 && buffer_dialog_query.count == 0 && buffers.count > 0) {
        rebuild_buffer_dialog_entries();
    }

    List_Dialog_Geometry geometry = { 0 };

    if (!begin_list_dialog_frame(command_buffer, "Buffers", NULL, " Buffers: ", NULL, "Type to filter buffers...", &buffer_dialog_text_input, buffer_dialog_entries.count, &buffer_dialog_index, &buffer_dialog_scroll, true, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    if (buffer_dialog_entries.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "(no matching buffers)");
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index   = first_item_index + row;
            int buffer_index = buffer_dialog_entries.data[list_index];
            Buffer *buffer   = &buffers.data[buffer_index];
            bool selected    = (list_index == buffer_dialog_index);
            bool is_current  = (buffer_index == current_buffer);
            int row_y        = list_start_y + row;

            Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style muted_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            char name_buffer[256];

            format_buffer_display_name(buffer, name_buffer, (int)sizeof(name_buffer));

            const int marker_columns = 3;
            const char *marker       = selected ? " \xe2\x96\xb8 " : (is_current ? " \xe2\x80\xa2 " : "   ");
            const char *badge        = buffer->dirty ? "[ modified ]  " : (is_current ? "[ active ]  " : "  ");
            int badge_length         = (int)strlen(badge);
            int maximum_name_width   = MAX(0, inner_width - marker_columns - badge_length - 1);
            String name_string       = string_from_constant_cstring(name_buffer);

            push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

            if (buffer_dialog_query.count > 0) {
                Fuzzy_Match_Positions positions = { 0 };
                String basename                 = get_fuzzy_path_basename(name_string);

                fuzzy_match_file_path_with_positions(name_string, basename, buffer_dialog_query, NULL, &positions);
                render_fuzzy_highlighted_file_path(command_buffer, start_x + 1 + marker_columns, row_y, maximum_name_width, name_string, RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, row_style, &positions);
            } else {
                render_fuzzy_highlighted_file_path(command_buffer, start_x + 1 + marker_columns, row_y, maximum_name_width, name_string, selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED, row_style, RENDER_STYLE_DIALOG_TITLE, row_style, NULL);
            }

            push_cstring_command(command_buffer, start_x + 1 + inner_width - badge_length, row_y, muted_style, badge);
        }

        push_end_scroll_region_command(command_buffer);
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, buffer_dialog_entries.count, buffer_dialog_scroll.position);
    }

    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Up/Down: Move   Enter: Switch   Esc: Close");
}

void render_settings_dialog(Draw_Command_Buffer *command_buffer) {
    int visible_setting_count = get_visible_setting_count();

    if (visible_setting_count <= 0) return;

    settings_dialog_index = MIN(MAX(0, settings_dialog_index), visible_setting_count - 1);

    const int minimum_box_width = 48;
    const int desired_height    = MAX(5 + visible_setting_count, get_popup_height());
    int start_y                 = get_popup_start_y();
    int box_height              = MIN(desired_height, MAX(0, window_height - start_y));

    if (window_width < minimum_box_width || box_height < 6 || start_y + box_height > window_height) {
        int descriptor_index = get_visible_setting_descriptor_index(settings_dialog_index);

        if (descriptor_index < 0) return;

        const Setting_Descriptor *descriptor = &setting_descriptors[descriptor_index];

        char value_buffer[64];

        format_setting_value(descriptor, value_buffer, (int)sizeof(value_buffer), false);

        int y = MAX(0, window_height / 2);

        char bar_buffer[96];

        int bar_length = clamp_snprintf_length(snprintf(bar_buffer, sizeof(bar_buffer), " %s: %s [Enter] [Esc] ", descriptor->label, value_buffer), (int)sizeof(bar_buffer));

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_text_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)bar_buffer, .count = MIN(bar_length, window_width) });

        return;
    }

    int box_width            = get_dialog_width(minimum_box_width);
    int start_x              = (window_width - box_width) / 2;
    int inner_width          = box_width - 2;
    int maximum_visible_rows = MAX(1, box_height - 5);
    int visible_rows         = MIN(visible_setting_count, maximum_visible_rows);

    clamp_list_dialog_scroll(&settings_dialog_index, &settings_dialog_scroll, visible_setting_count, maximum_visible_rows, false);

    int first_item_index   = 0;
    int draw_row_count     = 0;
    float32 sub_row_offset = 0.0f;

    compute_list_dialog_draw_window(settings_dialog_scroll.position, visible_setting_count, visible_rows, &first_item_index, &draw_row_count, &sub_row_offset);

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, "Settings", NULL, true, false, true);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, start_y + 2, visible_rows, visible_setting_count, settings_dialog_scroll.position);
    push_begin_scroll_region_command(command_buffer, start_x + 1, start_y + 2, inner_width, visible_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

    for (int row = 0; row < draw_row_count; row++) {
        int index            = first_item_index + row;
        int descriptor_index = get_visible_setting_descriptor_index(index);

        if (descriptor_index < 0) continue;

        const Setting_Descriptor *descriptor = &setting_descriptors[descriptor_index];

        char value_buffer[64];
        char plain_value_buffer[64];

        format_setting_value(descriptor, value_buffer, (int)sizeof(value_buffer), true);
        format_setting_value(descriptor, plain_value_buffer, (int)sizeof(plain_value_buffer), false);

        int value_length         = (int)strlen(value_buffer);
        bool selected            = (index == settings_dialog_index);
        bool is_boolean          = (descriptor->type == SETTING_BOOLEAN);
        bool boolean_value       = is_boolean ? (*(bool *)get_setting_value_pointer(descriptor)) : false;
        int row_y                = start_y + 2 + row;
        Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
        Render_Style value_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
        const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

        if (selected) {
            push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
        }

        push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);
        push_cstring_command(command_buffer, start_x + 4, row_y, row_style, descriptor->label);
        push_dialog_setting_value_command(command_buffer, start_x + 1 + inner_width - 2 - value_length, row_y, value_length, value_style, value_buffer, plain_value_buffer, selected, is_boolean, boolean_value);
    }

    push_end_scroll_region_command(command_buffer);
    render_dialog_scrollbar(command_buffer, start_x + box_width - 1, start_y + 2, visible_rows, visible_setting_count, settings_dialog_scroll.position);
    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Up/Down: Move   Left/Right: Edit   Esc: Close");
}

void render_compact_input_bar(Draw_Command_Buffer *command_buffer, const char *prefix, int prefix_length, const char *status, int status_length, Text_Input *input, int *output_cursor_x, int *output_cursor_y) {
    int box_width = MIN(window_width, 32);
    int start_x   = MAX(0, window_width - box_width);
    int available = MAX(0, box_width - prefix_length - status_length);

    push_rectangle_command(command_buffer, start_x, 0, box_width, 1, RENDER_STYLE_INVERTED);
    push_cstring_command(command_buffer, start_x, 0, RENDER_STYLE_INVERTED, prefix);

    int cursor_offset_x = 0;

    render_text_input_content(command_buffer, start_x + prefix_length, 0, available, RENDER_STYLE_INVERTED, input, &cursor_offset_x);

    if (status_length > 0) {
        push_text_command(command_buffer, start_x + box_width - status_length, 0, RENDER_STYLE_INVERTED, (String) { .data = (u8 *)status, .count = status_length });
    }

    *output_cursor_y = 0;
    *output_cursor_x = MIN(MAX(0, window_width - 1), start_x + prefix_length + cursor_offset_x);
}

void render_compact_find_bar(Draw_Command_Buffer *command_buffer, const char *prefix, int prefix_length, const char *status, int status_length, int *output_cursor_x, int *output_cursor_y) {
    render_compact_input_bar(command_buffer, prefix, prefix_length, status, status_length, &search_text_input, output_cursor_x, output_cursor_y);
}

void render_dialog_prompt_input_line(Draw_Command_Buffer *command_buffer, int start_x, int y, int inner_width, Render_Style prefix_style, const char *prefix, int prefix_length, const char *placeholder, const char *status, int status_length, Text_Input *input, int *cursor_offset_x) {
    int available = MAX(0, inner_width - prefix_length - status_length - 1);

    push_cstring_command(command_buffer, start_x, y, prefix_style, prefix);

    if (input->text == NULL || input->text->count == 0) {
        if (placeholder != NULL && placeholder[0] != '\0' && available > 0) {
            String placeholder_string = string_from_constant_cstring((char *)placeholder);
            int written_columns       = 0;
            String visible_holder     = string_new_with_capacity_and_allocator(placeholder_string.count + 1, temporary_allocator);

            append_truncated_utf8_text(&visible_holder, placeholder_string, 0, available, &written_columns);
            push_temporary_text_command(command_buffer, start_x + prefix_length, y, RENDER_STYLE_DIALOG_MUTED, visible_holder);
        }

        if (status_length > 0) {
            push_text_command(command_buffer, start_x + inner_width - status_length, y, RENDER_STYLE_DIALOG_MUTED, (String) { .data = (u8 *)status, .count = status_length });
        }

        *cursor_offset_x = prefix_length;

        return;
    }

    int local_cursor_offset = 0;

    render_text_input_content(command_buffer, start_x + prefix_length, y, available, RENDER_STYLE_DIALOG_BACKGROUND, input, &local_cursor_offset);

    if (status_length > 0) {
        push_text_command(command_buffer, start_x + inner_width - status_length, y, RENDER_STYLE_DIALOG_MUTED, (String) { .data = (u8 *)status, .count = status_length });
    }

    *cursor_offset_x = prefix_length + local_cursor_offset;
}

void render_find_input_line(Draw_Command_Buffer *command_buffer, int start_x, int y, int inner_width, Render_Style prefix_style, const char *prefix, int prefix_length, const char *placeholder, const char *status, int status_length, int *cursor_offset_x) {
    render_dialog_prompt_input_line(command_buffer, start_x, y, inner_width, prefix_style, prefix, prefix_length, placeholder, status, status_length, &search_text_input, cursor_offset_x);
}

void format_search_count_badge(bool in_progress, int match_count_value, int selected_position, bool truncated, char *badge, int badge_capacity, char *compact_status, int compact_capacity) {
    const char *plus_suffix = truncated ? "+" : "";

    if (in_progress && match_count_value == 0) {
        if (compact_status) snprintf(compact_status, (size_t)compact_capacity, " Searching... ");
        if (badge)          snprintf(badge, (size_t)badge_capacity, "Searching...");
    } else if (in_progress) {
        if (compact_status) snprintf(compact_status, (size_t)compact_capacity, " %d/%d%s... ", selected_position, match_count_value, plus_suffix);
        if (badge)          snprintf(badge, (size_t)badge_capacity, "%d/%d%s...", selected_position, match_count_value, plus_suffix);
    } else {
        if (compact_status) snprintf(compact_status, (size_t)compact_capacity, " %d/%d%s ", selected_position, match_count_value, plus_suffix);
        if (badge)          snprintf(badge, (size_t)badge_capacity, "%d/%d%s", selected_position, match_count_value, plus_suffix);
    }
}

void render_search_option_badges(Draw_Command_Buffer *command_buffer, int right_edge_x, int y, int minimum_start_x) {
    const char *case_label = search_case_sensitive ? "[Aa]" : "[aa]";
    const char *word_label = "[W]";
    int case_width         = 4;
    int word_width         = 3;
    int total_width        = case_width + 1 + word_width;
    int start_x            = right_edge_x - total_width;

    if (start_x < minimum_start_x) return;

    Render_Style case_style = search_case_sensitive ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
    Render_Style word_style = search_whole_word ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;

    push_cstring_command(command_buffer, start_x, y, case_style, case_label);
    push_cstring_command(command_buffer, start_x + case_width + 1, y, word_style, word_label);

    active_dialog_layout.has_search_options  = true;
    active_dialog_layout.search_options_y    = y;
    active_dialog_layout.case_option_start_x = start_x;
    active_dialog_layout.case_option_end_x   = start_x + case_width - 1;
    active_dialog_layout.word_option_start_x = start_x + case_width + 1;
    active_dialog_layout.word_option_end_x   = start_x + total_width - 1;
}

bool render_find_header(Draw_Command_Buffer *command_buffer, const char *title, int maximum_box_width, int minimum_window_height, int box_height, int *output_start_x, int *output_inner_width, int *output_cursor_x, int *output_cursor_y) {
    char compact_status[40] = "";
    char badge[40]          = "";

    if (search_query.count > 0) {
        format_search_count_badge(false, search_match_count, search_match_index, search_matches_truncated, badge, (int)sizeof(badge), compact_status, (int)sizeof(compact_status));
    }

    int compact_status_length = (int)strlen(compact_status);

    if (window_width < 20 || window_height < minimum_window_height) {
        render_compact_find_bar(command_buffer, " Find: ", 7, compact_status, compact_status_length, output_cursor_x, output_cursor_y);
        return false;
    }

    int box_width       = MIN(maximum_box_width, window_width);
    int inner_width     = box_width - 2;
    int start_x         = (window_width > box_width) ? (window_width - box_width - 1) : (window_width - box_width);
    int cursor_offset_x = 0;
    const char *prefix  = "  > ";
    int prefix_length   = 4;
    int options_reserve = (inner_width >= 20) ? 10 : 0;

    render_dialog_frame(command_buffer, start_x, 0, box_width, box_height, title, (search_query.count > 0) ? badge : NULL, false, box_height > get_list_dialog_header_rows(), false);
    set_active_dialog_layout(start_x, 0, box_width, box_height, 0, 0, 0, 0.0);
    push_dialog_input_field_command(command_buffer, start_x + 1, 1, inner_width, true, false);
    render_find_input_line(command_buffer, start_x + 1, 1, inner_width, RENDER_STYLE_DIALOG_TITLE, prefix, prefix_length, "Type to find...", "", options_reserve, &cursor_offset_x);

    if (options_reserve > 0) {
        render_search_option_badges(command_buffer, start_x + 1 + inner_width - 1, 1, start_x + 1 + prefix_length + 4);
    }

    *output_start_x     = start_x;
    *output_inner_width = inner_width;
    *output_cursor_y    = 1;
    *output_cursor_x    = start_x + 1 + cursor_offset_x;

    return true;
}

void render_find_box(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    int start_x     = 0;
    int inner_width = 0;
    int header_rows = get_list_dialog_header_rows();

    render_find_header(command_buffer, "Find", 50, header_rows, header_rows, &start_x, &inner_width, output_cursor_x, output_cursor_y);
}

void render_goto_line_box(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    int total_lines = (buffers.count > 0) ? MAX(1, get_current_buffer()->lines.count) : 1;
    char badge[32]  = "";

    if (goto_line_query.count == 0) {
        snprintf(badge, sizeof(badge), "%d/%d", goto_line_saved_cursor_y + 1, total_lines);
    } else {
        int target_line   = 1;
        int target_column = 1;

        if (parse_goto_line_query(goto_line_query, goto_line_saved_cursor_y + 1, &target_line, &target_column)) {
            int clamped_line = MIN(MAX(1, target_line), total_lines);
            snprintf(badge, sizeof(badge), "%d/%d", clamped_line, total_lines);
        } else {
            snprintf(badge, sizeof(badge), "invalid");
        }
    }

    int header_rows = get_list_dialog_header_rows();

    if (window_width < 20 || window_height < header_rows) {
        char compact_status[36] = "";

        snprintf(compact_status, sizeof(compact_status), " %s ", badge);
        render_compact_input_bar(command_buffer, " Go to: ", 8, compact_status, (int)strlen(compact_status), &goto_line_text_input, output_cursor_x, output_cursor_y);

        return;
    }

    int box_width       = MIN(46, window_width);
    int inner_width     = box_width - 2;
    int start_x         = (window_width > box_width) ? (window_width - box_width - 1) : (window_width - box_width);
    int cursor_offset_x = 0;

    render_dialog_frame(command_buffer, start_x, 0, box_width, header_rows, "Go to Line", badge, false, false, false);
    set_active_dialog_layout(start_x, 0, box_width, header_rows, 0, 0, 0, 0.0);
    push_dialog_input_field_command(command_buffer, start_x + 1, 1, inner_width, true, false);
    render_dialog_prompt_input_line(command_buffer, start_x + 1, 1, inner_width, RENDER_STYLE_DIALOG_TITLE, "  > ", 4, "line or line:column", "", 0, &goto_line_text_input, &cursor_offset_x);

    *output_cursor_y = 1;
    *output_cursor_x = start_x + 1 + cursor_offset_x;
}

void render_find_list_box(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    int start_x     = 0;
    int inner_width = 0;

    int header_rows          = get_list_dialog_header_rows();
    int maximum_visible_rows = MIN(12, MAX(1, window_height - header_rows - 2));
    int visible_rows         = 0;
    int box_height           = header_rows;

    if (search_query.count > 0) {
        visible_rows = (search_matches.count == 0) ? 1 : MIN(search_matches.count, maximum_visible_rows);
        box_height   = header_rows + 1 + visible_rows;
    }

    if (!render_find_header(command_buffer, "Find in File", 72, header_rows + 2, box_height, &start_x, &inner_width, output_cursor_x, output_cursor_y)) {
        return;
    }

    if (search_query.count == 0) return;

    int list_start_y = header_rows;

    if (search_matches.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "(no matches)");
        return;
    }

    Buffer *active = get_current_buffer();

    clamp_list_dialog_scroll(&search_selected_index, &search_list_scroll, search_matches.count, visible_rows, true);

    int first_item_index   = 0;
    int draw_row_count     = 0;
    float32 sub_row_offset = 0.0f;

    compute_list_dialog_draw_window(search_list_scroll.position, search_matches.count, visible_rows, &first_item_index, &draw_row_count, &sub_row_offset);

    active_dialog_layout.list_start_y         = list_start_y;
    active_dialog_layout.list_viewport_rows   = visible_rows;
    active_dialog_layout.list_total_items     = search_matches.count;
    active_dialog_layout.list_scroll_position = search_list_scroll.position;

    const int marker_columns = 3;
    const int column_gap     = 2;
    int digit_width          = MAX(1, search_maximum_location_width);
    int content_width        = MAX(0, inner_width - marker_columns);
    int usable_width         = MAX(0, content_width - 1);
    int location_column_width = MIN(usable_width, digit_width + 1);
    int preview_start_x       = start_x + 1 + marker_columns + location_column_width + column_gap;
    int preview_available     = MAX(0, usable_width - location_column_width - column_gap);
    const Syntax_Definition *syntax = settings.syntax_highlighting ? find_syntax_for_buffer(active) : NULL;

    push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, visible_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

    for (int row = 0; row < draw_row_count; row++) {
        int match_index          = first_item_index + row;
        Search_Match match       = search_matches.data[match_index];

        if (match.y < 0 || match.y >= active->lines.count) continue;

        bool selected            = (match_index == search_selected_index);
        String line              = active->lines.data[match.y];
        int row_y                = list_start_y + row;
        Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
        Render_Style muted_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
        const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

        if (selected) {
            push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
        }

        push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

        char line_prefix[32];

        int line_prefix_length = clamp_snprintf_length(snprintf(line_prefix, sizeof(line_prefix), "%*d:", digit_width, match.y + 1), (int)sizeof(line_prefix));
        int prefix_columns     = MIN(location_column_width, line_prefix_length);

        push_text_command(command_buffer, start_x + 1 + marker_columns, row_y, muted_style, (String) { .data = (u8 *)line_prefix, .count = prefix_columns });

        int match_length               = (match.length > 0) ? match.length : search_query.count;
        int preview_start              = compute_match_preview_start(line, match.x, match_length, preview_available);
        Syntax_Line_State syntax_state = (syntax != NULL) ? syntax_get_line_start_state(syntax, active, match.y) : (Syntax_Line_State) { 0 };

        render_dialog_line_preview(command_buffer, preview_start_x, row_y, line, preview_start, preview_available, syntax, syntax_state, row_style);
    }

    push_end_scroll_region_command(command_buffer);
    render_dialog_scrollbar(command_buffer, start_x + active_dialog_layout.width - 1, list_start_y, visible_rows, search_matches.count, search_list_scroll.position);
}

void render_find_in_buffers_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    bool has_matches        = (search_query.count > 0 && search_matches.count > 0);
    int displayed_count     = has_matches ? search_matches.count : 0;
    char compact_status[40] = "";
    char badge[40]          = "";

    if (search_query.count > 0) {
        format_search_count_badge(find_in_buffers_in_progress, search_match_count, search_match_index, search_matches_truncated, badge, (int)sizeof(badge), compact_status, (int)sizeof(compact_status));
    }

    List_Dialog_Geometry geometry = { 0 };
    if (!begin_list_dialog_frame(command_buffer, "Find in Buffers", (search_query.count > 0) ? badge : NULL, " Find all: ", compact_status, "Type to search across all open buffers...", &search_text_input, displayed_count, &search_selected_index, &search_list_scroll, false, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    render_search_option_badges(command_buffer, start_x + 1 + inner_width - 1, start_y + 1, start_x + 10);

    if (search_query.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "Enter search text to see matches across open buffers");
    } else if (search_matches.count == 0) {
        const char *empty_message = find_in_buffers_in_progress ? "Searching..." : "(no matches)";
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, empty_message);
    } else {
        const int marker_columns   = 3;
        const int column_gap       = 2;
        int content_width          = MAX(0, inner_width - marker_columns);
        int usable_width           = MAX(0, content_width - 1);
        int maximum_location_width = compute_maximum_search_location_width(usable_width, column_gap);

        if (cached_find_in_buffers_match_count != search_matches.count || cached_find_in_buffers_maximum_width_limit != maximum_location_width) {
            int computed_width = 0;

            for (int i = 0; i < search_matches.count; i++) {
                Search_Match match = search_matches.data[i];

                if (match.buffer_index < 0 || match.buffer_index >= buffers.count) continue;

                Buffer *buffer = &buffers.data[match.buffer_index];

                char name_buffer[256];

                format_buffer_display_name(buffer, name_buffer, (int)sizeof(name_buffer));

                String name_string  = string_from_constant_cstring(name_buffer);
                int candidate_width = count_utf8_display_columns(name_string, 0, name_string.count) + 1 + count_decimal_digits(match.y + 1);

                if (candidate_width > computed_width) {
                    computed_width = MIN(maximum_location_width, candidate_width);
                    if (computed_width == maximum_location_width) break;
                }
            }

            cached_find_in_buffers_location_width      = computed_width;
            cached_find_in_buffers_match_count         = search_matches.count;
            cached_find_in_buffers_maximum_width_limit = maximum_location_width;
        }

        int location_column_width = cached_find_in_buffers_location_width;
        int preview_start_x       = start_x + 1 + marker_columns + location_column_width + column_gap;
        int preview_available     = MAX(0, usable_width - location_column_width - column_gap);

        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int match_index          = first_item_index + row;
            Search_Match match       = search_matches.data[match_index];

            if (match.buffer_index < 0 || match.buffer_index >= buffers.count) continue;

            Buffer *buffer           = &buffers.data[match.buffer_index];

            if (match.y < 0 || match.y >= buffer->lines.count) continue;

            bool selected            = (match_index == search_selected_index);
            String line              = buffer->lines.data[match.y];
            int row_y                = list_start_y + row;
            Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style muted_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
            const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

            char name_buffer[256];

            format_buffer_display_name(buffer, name_buffer, (int)sizeof(name_buffer));

            String name_string   = string_from_constant_cstring(name_buffer);
            String location_text = format_aligned_search_location(name_string, match.y + 1, location_column_width);

            push_temporary_text_command(command_buffer, start_x + 1 + marker_columns, row_y, muted_style, location_text);

            int preview_start               = compute_match_preview_start(line, match.x, match.length, preview_available);
            const Syntax_Definition *syntax = settings.syntax_highlighting ? find_syntax_for_buffer(buffer) : NULL;
            Syntax_Line_State syntax_state  = (syntax != NULL) ? syntax_get_line_start_state(syntax, buffer, match.y) : (Syntax_Line_State) { 0 };

            render_dialog_line_preview(command_buffer, preview_start_x, row_y, line, preview_start, preview_available, syntax, syntax_state, row_style);
        }

        push_end_scroll_region_command(command_buffer);
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, search_matches.count, search_list_scroll.position);
    }

    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Up/Down: Move   Enter: Jump   Esc: Close");
}

String format_save_as_folder_prefix_temporary(int maximum_columns) {
    if (maximum_columns <= 0) {
        return (String) { 0 };
    }

    String raw_folder = { 0 };

    if (save_as_selected_directory_relative.count == 0) {
        raw_folder = string_from_constant_cstring("./");
    } else {
        raw_folder = string_new_with_capacity_and_allocator(save_as_selected_directory_relative.count + 2, temporary_allocator);
        string_append(&raw_folder, save_as_selected_directory_relative);
        string_append_byte(&raw_folder, '/');
    }

    int total_columns = count_utf8_display_columns(raw_folder, 0, raw_folder.count);

    if (total_columns <= maximum_columns) {
        return raw_folder;
    }

    if (maximum_columns <= 3) {
        return (String) { 0 };
    }

    int tail_columns = maximum_columns - 3;
    int skip_columns = total_columns - tail_columns;
    int byte_index   = 0;
    int skipped      = 0;

    while (byte_index < raw_folder.count && skipped < skip_columns) {
        int span = utf8_character_byte_count(raw_folder, byte_index);

        if (span <= 0) break;

        int character_width  = utf8_character_display_width(raw_folder, byte_index, span);
        byte_index          += span;
        skipped             += character_width;
    }

    int written_tail = 0;
    String output    = string_new_with_capacity_and_allocator(maximum_columns * 4 + 8, temporary_allocator);

    string_append_cstring(&output, "...");
    append_truncated_utf8_text(&output, raw_folder, byte_index, tail_columns, &written_tail);

    return output;
}

void render_save_as_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    const int minimum_box_width = 48;
    const char *title           = save_as_is_save_as ? "Save File As" : "Save File";
    const char *compact_prefix  = save_as_is_save_as ? " Save As: " : " Save: ";
    int entry_count             = get_save_as_entry_count();
    char count_badge[32];

    if (save_as_filter_query.count > 0 && (save_as_indexing || save_as_filtering)) {
        if (entry_count == 0) {
            snprintf(count_badge, sizeof(count_badge), "Searching...");
        } else {
            int clamped_index = MIN(MAX(0, save_as_selected_index), entry_count - 1);
            snprintf(count_badge, sizeof(count_badge), "%d/%d...", clamped_index + 1, entry_count);
        }
    } else if (save_as_filter_query.count == 0 && save_as_indexing) {
        snprintf(count_badge, sizeof(count_badge), "%d (indexing...)", entry_count);
    } else if (entry_count > 0) {
        int clamped_index = MIN(MAX(0, save_as_selected_index), entry_count - 1);
        snprintf(count_badge, sizeof(count_badge), "%d/%d", clamped_index + 1, entry_count);
    } else {
        snprintf(count_badge, sizeof(count_badge), "0");
    }

    int start_y              = get_popup_start_y();
    int box_height           = get_popup_height();
    int header_rows          = get_save_as_dialog_header_rows();
    int maximum_visible_rows = MAX(1, box_height - header_rows - 3);

    clamp_list_dialog_scroll(&save_as_selected_index, &save_as_scroll, entry_count, maximum_visible_rows, false);

    bool is_absolute_input = platform_is_absolute_path(trim_string(save_as_input));

    if (window_width < minimum_box_width || box_height < header_rows + 4 || start_y + box_height > window_height) {
        active_dialog_layout = (Dialog_Layout) { 0 };

        int prefix_length      = (int)strlen(compact_prefix);
        int y                  = MAX(0, window_height / 2);
        int available          = MAX(0, window_width - prefix_length);
        int folder_columns     = 0;

        push_rectangle_command(command_buffer, 0, y, window_width, 1, RENDER_STYLE_INVERTED);
        push_cstring_command(command_buffer, 0, y, RENDER_STYLE_INVERTED, compact_prefix);

        if (!is_absolute_input && available > 1) {
            int maximum_folder_columns = available - MIN(available, MAX(8, available / 2));
            String folder_prefix       = format_save_as_folder_prefix_temporary(maximum_folder_columns);

            if (folder_prefix.count > 0) {
                push_temporary_text_command(command_buffer, prefix_length, y, RENDER_STYLE_INVERTED, folder_prefix);
                folder_columns = count_utf8_display_columns(folder_prefix, 0, folder_prefix.count);
            }
        }

        int cursor_offset_x = 0;
        int input_available = MAX(0, available - folder_columns);

        render_text_input_content(command_buffer, prefix_length + folder_columns, y, input_available, RENDER_STYLE_INVERTED, &save_as_text_input, &cursor_offset_x);

        *output_cursor_y = y;
        *output_cursor_x = MIN(MAX(0, window_width - 1), prefix_length + folder_columns + cursor_offset_x);

        return;
    }

    int first_item_index   = 0;
    int draw_row_count     = 0;
    float32 sub_row_offset = 0.0f;

    compute_list_dialog_draw_window(save_as_scroll.position, entry_count, maximum_visible_rows, &first_item_index, &draw_row_count, &sub_row_offset);

    int box_width    = get_dialog_width(minimum_box_width);
    int start_x      = (window_width - box_width) / 2;
    int inner_width  = box_width - 2;
    int list_start_y = start_y + header_rows;

    render_dialog_frame(command_buffer, start_x, start_y, box_width, box_height, title, count_badge, true, false, true);
    push_dialog_separator_command(command_buffer, start_x, start_y + header_rows - 1, box_width, RENDER_STYLE_DIALOG_BORDER);
    set_active_dialog_layout(start_x, start_y, box_width, box_height, list_start_y, maximum_visible_rows, entry_count, save_as_scroll.position);

    resolve_dialog_input_row_bounds(start_y, 0, &active_dialog_layout.primary_input_minimum_y, &active_dialog_layout.primary_input_maximum_y);
    resolve_dialog_input_row_bounds(start_y, 1, &active_dialog_layout.secondary_input_minimum_y, &active_dialog_layout.secondary_input_maximum_y);

    bool filename_focused        = (save_as_focus == SAVE_AS_FOCUS_FILENAME);
    const char *save_to_label    = filename_focused ? " \xe2\x96\xb8 Save to: " : "   Save to: ";
    const int label_columns      = 12;
    int available_after_label    = MAX(1, inner_width - label_columns - 2);
    int folder_columns           = 0;

    push_dialog_input_field_command(command_buffer, start_x + 1, start_y + 1, inner_width, filename_focused, true);
    push_cstring_command(command_buffer, start_x + 1, start_y + 1, filename_focused ? RENDER_STYLE_DIALOG_TITLE : RENDER_STYLE_DIALOG_MUTED, save_to_label);

    if (!is_absolute_input) {
        int minimum_input_columns  = MIN(available_after_label, MAX(16, available_after_label / 2));
        int maximum_folder_columns = MAX(0, available_after_label - minimum_input_columns);
        String folder_prefix       = format_save_as_folder_prefix_temporary(maximum_folder_columns);

        if (folder_prefix.count > 0) {
            push_temporary_text_command(command_buffer, start_x + 1 + label_columns, start_y + 1, RENDER_STYLE_DIALOG_MUTED, folder_prefix);
            folder_columns = count_utf8_display_columns(folder_prefix, 0, folder_prefix.count);
        }
    }

    int input_start_x            = start_x + 1 + label_columns + folder_columns;
    int input_available          = MAX(1, available_after_label - folder_columns);
    int filename_cursor_offset_x = 0;

    if (save_as_input.count == 0) {
        String placeholder_string = string_from_constant_cstring("Enter filename...");
        int written_columns       = 0;
        String visible_holder     = string_new_with_capacity_and_allocator(placeholder_string.count + 1, temporary_allocator);

        append_truncated_utf8_text(&visible_holder, placeholder_string, 0, input_available, &written_columns);
        push_temporary_text_command(command_buffer, input_start_x, start_y + 1, RENDER_STYLE_DIALOG_MUTED, visible_holder);
    } else {
        render_text_input_content(command_buffer, input_start_x, start_y + 1, input_available, RENDER_STYLE_DIALOG_BACKGROUND, &save_as_text_input, &filename_cursor_offset_x);
    }

    if (filename_focused) {
        *output_cursor_y = start_y + 1;
        *output_cursor_x = MIN(MAX(0, window_width - 1), input_start_x + filename_cursor_offset_x);
    }

    bool filter_focused      = (save_as_focus == SAVE_AS_FOCUS_FILTER);
    const char *filter_label = filter_focused ? " \xe2\x96\xb8 Filter:  " : "   Filter:  ";
    int filter_cursor_x      = 0;
    int filter_cursor_y      = 0;

    push_dialog_input_field_command(command_buffer, start_x + 1, start_y + 2, inner_width, filter_focused, true);
    render_dialog_query_header(command_buffer, start_x + 1, start_y + 2, inner_width, 2, filter_focused ? RENDER_STYLE_DIALOG_TITLE : RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_BACKGROUND, filter_label, "Type to filter folders...", &save_as_filter_text_input, &filter_cursor_x, &filter_cursor_y);

    if (filter_focused) {
        *output_cursor_x = filter_cursor_x;
        *output_cursor_y = filter_cursor_y;
    }

    if (entry_count == 0) {
        const char *empty_message = "(no folders)";

        if (save_as_filter_query.count > 0) {
            empty_message = (save_as_indexing || save_as_filtering) ? "Searching..." : "(no matching folders)";
        }

        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, empty_message);
    } else if (save_as_filter_query.count > 0) {
        if (save_as_displayed_directories != NULL) {
            push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, maximum_visible_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

            for (int row = 0; row < draw_row_count; row++) {
                int list_index      = first_item_index + row;
                int directory_index = save_as_filtered_entries.data[list_index];

                if (directory_index < 0 || directory_index >= save_as_displayed_directories->entries.count) continue;

                Folder_File_Entry *entry = &save_as_displayed_directories->entries.data[directory_index];
                bool selected            = (list_index == save_as_selected_index);
                int row_y                = list_start_y + row;
                Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_TITLE;
                const int marker_columns = 3;
                const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

                if (selected) {
                    push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
                }

                push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

                String entry_label = { 0 };

                if (entry->relative_path.count == 0) {
                    entry_label = string_from_constant_cstring("./");
                } else {
                    entry_label = string_new_with_capacity_and_allocator(entry->relative_path.count + 2, temporary_allocator);
                    string_append(&entry_label, entry->relative_path);
                    string_append_byte(&entry_label, '/');
                }

                Fuzzy_Match_Positions positions = { 0 };
                String basename                 = (entry->relative_path.count == 0) ? string_from_constant_cstring("./") : get_path_basename(entry->relative_path);

                fuzzy_match_file_path_with_positions(entry_label, basename, save_as_filter_query, NULL, &positions);
                render_fuzzy_highlighted_file_path(command_buffer, start_x + 1 + marker_columns, row_y, MAX(0, inner_width - marker_columns - 1), entry_label, RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, row_style, &positions);
            }

            push_end_scroll_region_command(command_buffer);
        }
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, maximum_visible_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index           = first_item_index + row;
            File_Tree_Entry *entry   = &save_as_directory_tree.data[list_index];
            bool selected            = (list_index == save_as_selected_index);
            int row_y                = list_start_y + row;
            Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_TITLE;
            const int marker_columns = 3;
            const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

            int available_columns = MAX(0, inner_width - marker_columns - 1);
            int indent_columns    = MIN(available_columns, entry->depth * 2);
            int cursor_column_x   = start_x + 1 + marker_columns + indent_columns;
            int remaining         = MAX(0, available_columns - indent_columns);

            if (remaining >= 2) {
                if (entry->relative_path.count > 0 && entry->has_children) {
                    const char *icon = entry->is_expanded ? "\xe2\x96\xbe " : "\xe2\x96\xb8 ";
                    push_cstring_command(command_buffer, cursor_column_x, row_y, row_style, icon);
                }

                cursor_column_x += 2;
                remaining       -= 2;
            } else {
                remaining = 0;
            }

            if (remaining > 0) {
                String entry_label = { 0 };

                if (entry->relative_path.count == 0) {
                    entry_label = string_from_constant_cstring("./");
                } else {
                    entry_label = string_new_with_capacity_and_allocator(entry->name.count + 2, temporary_allocator);
                    string_append(&entry_label, entry->name);
                    string_append_byte(&entry_label, '/');
                }

                int written_columns = 0;
                String visible_name = string_new_with_capacity_and_allocator(remaining + 8, temporary_allocator);

                append_truncated_utf8_text(&visible_name, entry_label, 0, remaining, &written_columns);
                push_temporary_text_command(command_buffer, cursor_column_x, row_y, row_style, visible_name);
            }
        }

        push_end_scroll_region_command(command_buffer);
    }

    if (entry_count > maximum_visible_rows) {
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, maximum_visible_rows, entry_count, save_as_scroll.position);
    }

    if (save_as_error.count > 0) {
        char *error_cstring = to_cstring_with_allocator(save_as_error, temporary_allocator);
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_TITLE, error_cstring);
    } else {
        const char *hint = filename_focused ? "Arrows: Folder/Expand   Tab: Filter   Enter: Save   Esc: Cancel" : "Arrows: Browse/Expand   Tab/Enter: Filename   Esc: Cancel";
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, hint);
    }
}

void render_actions_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    List_Dialog_Geometry geometry = { 0 };

    if (!begin_list_dialog_frame(command_buffer, "Actions", NULL, " Actions: ", NULL, "Type to filter actions...", &action_dialog_text_input, action_dialog_entries.count, &action_dialog_index, &action_dialog_scroll, true, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    if (action_dialog_entries.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "(no matching actions)");
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index           = first_item_index + row;
            int action_index         = action_dialog_entries.data[list_index];
            const Action *action     = &actions[action_index];
            const char *shortcut     = get_action_keybinding_label(action->id);
            int shortcut_length      = (int)strlen(shortcut);
            bool selected            = (list_index == action_dialog_index);
            int row_y                = list_start_y + row;
            Render_Style style       = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style muted_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
            const int marker_columns = 3;
            const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, style, marker);

            const char *label       = get_action_label(action);
            int right_width         = (shortcut_length > 0) ? (shortcut_length + 2) : 2;
            int separator_minimum   = (shortcut_length > 0) ? 1 : 0;
            int maximum_label_width = MAX(0, inner_width - marker_columns - right_width - separator_minimum);
            String label_string     = string_from_constant_cstring(label);

            if (action_dialog_query.count > 0) {
                Fuzzy_Match_Positions label_positions = { 0 };

                fuzzy_match_bytes_with_positions(label_string.data, label_string.count, action_dialog_query.data, action_dialog_query.count, &label_positions);
                render_fuzzy_highlighted_text(command_buffer, start_x + 1 + marker_columns, row_y, maximum_label_width, label_string, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, style, &label_positions);
            } else {
                int written_columns  = 0;
                String visible_label = string_new_with_capacity_and_allocator(maximum_label_width * 4 + 4, temporary_allocator);

                append_truncated_utf8_text(&visible_label, label_string, 0, maximum_label_width, &written_columns);
                push_temporary_text_command(command_buffer, start_x + 1 + marker_columns, row_y, style, visible_label);
            }

            if (shortcut_length > 0) {
                String shortcut_string = { .data = (u8 *)shortcut, .count = shortcut_length };

                if (action_dialog_query.count > 0) {
                    Fuzzy_Match_Positions shortcut_positions = { 0 };
                    Fuzzy_Match_Result shortcut_match        = fuzzy_match_bytes_with_positions(shortcut_string.data, shortcut_string.count, action_dialog_query.data, action_dialog_query.count, &shortcut_positions);

                    if (shortcut_match.matched) {
                        render_fuzzy_highlighted_text(command_buffer, start_x + 1 + inner_width - 2 - shortcut_length, row_y, shortcut_length, shortcut_string, RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_TITLE, style, &shortcut_positions);
                    } else {
                        push_text_command(command_buffer, start_x + 1 + inner_width - 2 - shortcut_length, row_y, muted_style, shortcut_string);
                    }
                } else {
                    push_text_command(command_buffer, start_x + 1 + inner_width - 2 - shortcut_length, row_y, muted_style, shortcut_string);
                }
            }
        }

        push_end_scroll_region_command(command_buffer);
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, action_dialog_entries.count, action_dialog_scroll.position);
    }

    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Up/Down: Move   Enter: Run   Esc: Close");
}

void render_keybindings_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    List_Dialog_Geometry geometry = { 0 };

    if (!begin_list_dialog_frame(command_buffer, "Keybindings", NULL, " Keybindings: ", NULL, "Type to filter actions or shortcuts...", &keybindings_dialog_text_input, keybindings_dialog_entries.count, &keybindings_dialog_index, &keybindings_dialog_scroll, true, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    if (keybindings_dialog_entries.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "(no matching actions)");
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index           = first_item_index + row;
            int action_index         = keybindings_dialog_entries.data[list_index];
            const Action *action     = &actions[action_index];
            bool selected            = (list_index == keybindings_dialog_index);
            bool modified            = is_action_keybinding_modified(action->id);
            bool is_capturing_row    = (keybindings_capture == KEYBINDING_CAPTURE_REPLACE || keybindings_capture == KEYBINDING_CAPTURE_ADD) && action->id == keybindings_capture_action_id;
            int row_y                = list_start_y + row;
            Render_Style style       = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style muted_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
            const int marker_columns = 3;
            const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

            char badge_buffer[160];

            if (is_capturing_row) {
                snprintf(badge_buffer, sizeof(badge_buffer), "%s", (keybindings_capture == KEYBINDING_CAPTURE_ADD) ? "[ Press extra shortcut... (Esc) ]" : "[ Press shortcut... (Esc) ]");
            } else {
                format_action_keybindings_summary(action->id, badge_buffer, (int)sizeof(badge_buffer), true);
            }

            const char *modified_suffix = modified ? "  *" : "   ";
            int badge_length            = (int)strlen(badge_buffer);
            int right_width             = badge_length + 3 + 2;
            int maximum_label_width     = MAX(0, inner_width - marker_columns - right_width - 1);
            String label_string         = string_from_constant_cstring(get_action_label(action));

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, style, marker);

            if (keybindings_dialog_query.count > 0) {
                Fuzzy_Match_Positions label_positions = { 0 };

                fuzzy_match_bytes_with_positions(label_string.data, label_string.count, keybindings_dialog_query.data, keybindings_dialog_query.count, &label_positions);
                render_fuzzy_highlighted_text(command_buffer, start_x + 1 + marker_columns, row_y, maximum_label_width, label_string, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, style, &label_positions);
            } else {
                int written_columns  = 0;
                String visible_label = string_new_with_capacity_and_allocator(maximum_label_width * 4 + 4, temporary_allocator);

                append_truncated_utf8_text(&visible_label, label_string, 0, maximum_label_width, &written_columns);
                push_temporary_text_command(command_buffer, start_x + 1 + marker_columns, row_y, style, visible_label);
            }

            int right_start_x = start_x + 1 + inner_width - 2 - badge_length - 3;

            if (badge_length > 0 && right_start_x >= start_x + 1 + marker_columns) {
                String badge_string = { .data = (u8 *)badge_buffer, .count = badge_length };

                if (is_capturing_row) {
                    push_text_with_background_command(command_buffer, right_start_x, row_y, RENDER_STYLE_DIALOG_TITLE, style, badge_string);
                } else if (keybindings_dialog_query.count > 0) {
                    Fuzzy_Match_Positions shortcut_positions = { 0 };
                    Fuzzy_Match_Result shortcut_match        = fuzzy_match_bytes_with_positions(badge_string.data, badge_string.count, keybindings_dialog_query.data, keybindings_dialog_query.count, &shortcut_positions);

                    if (shortcut_match.matched) {
                        render_fuzzy_highlighted_text(command_buffer, right_start_x, row_y, badge_length, badge_string, RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_TITLE, style, &shortcut_positions);
                    } else {
                        push_text_command(command_buffer, right_start_x, row_y, muted_style, badge_string);
                    }
                } else {
                    push_text_command(command_buffer, right_start_x, row_y, muted_style, badge_string);
                }

                if (modified) {
                    push_cstring_command(command_buffer, right_start_x + badge_length, row_y, selected ? RENDER_STYLE_DIALOG_TITLE : RENDER_STYLE_DIALOG_TITLE, modified_suffix);
                }
            }
        }

        push_end_scroll_region_command(command_buffer);
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, keybindings_dialog_entries.count, keybindings_dialog_scroll.position);
    }

    if (keybindings_capture == KEYBINDING_CAPTURE_CONFIRM_CONFLICT) {
        char formatted_key[48];
        char footer_buffer[256];

        format_keybinding_key(keybindings_pending_conflict_key, formatted_key, (int)sizeof(formatted_key));
        const Action *owner = find_action_by_id(keybindings_pending_conflict_owner);
        const char *owner_label = owner ? get_action_label(owner) : "another action";

        snprintf(footer_buffer, sizeof(footer_buffer), "%s is already bound to \"%s\"  -  Enter: Replace   Esc: Cancel", formatted_key, owner_label);
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_TITLE, footer_buffer);
    } else if (keybindings_capture == KEYBINDING_CAPTURE_REPLACE || keybindings_capture == KEYBINDING_CAPTURE_ADD) {
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_TITLE, "Press key combination (Ctrl/Alt/Cmd + key, F1-F12, or navigation)   Esc: Cancel");
    } else {
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Enter: Rebind   Shift+Enter: Add   Alt+Del: Unbind   Alt+R: Reset   Esc: Close");
    }
}

void render_file_explorer_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    int entry_count = get_file_explorer_entry_count();

    char count_badge[32];

    if (file_explorer_query.count > 0 && (file_explorer_indexing || file_explorer_filtering)) {
        if (entry_count == 0) {
            snprintf(count_badge, sizeof(count_badge), "Searching...");
        } else {
            int clamped_index = MIN(MAX(0, file_explorer_index), entry_count - 1);
            snprintf(count_badge, sizeof(count_badge), "%d/%d%s...", clamped_index + 1, entry_count, file_explorer_filtered_truncated ? "+" : "");
        }
    } else if (file_explorer_query.count == 0 && file_explorer_indexing) {
        snprintf(count_badge, sizeof(count_badge), "%d (indexing...)", entry_count);
    } else if (entry_count > 0) {
        int clamped_index = MIN(MAX(0, file_explorer_index), entry_count - 1);
        snprintf(count_badge, sizeof(count_badge), "%d/%d%s", clamped_index + 1, entry_count, (file_explorer_query.count > 0 && file_explorer_filtered_truncated) ? "+" : "");
    } else {
        snprintf(count_badge, sizeof(count_badge), "0");
    }

    List_Dialog_Geometry geometry = { 0 };
    if (!begin_list_dialog_frame(command_buffer, "Files", count_badge, " Files: ", NULL, "Type to filter files...", &file_explorer_text_input, entry_count, &file_explorer_index, &file_explorer_scroll, false, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    if (entry_count == 0) {
        const char *empty_message = "(empty folder)";

        if (file_explorer_query.count > 0) {
            empty_message = (file_explorer_indexing || file_explorer_filtering) ? "Searching..." : "(no matching files)";
        }

        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, empty_message);
    } else if (file_explorer_query.count > 0) {
        if (file_explorer_displayed_files != NULL) {
            String path_query = { 0 };
            parse_file_explorer_query(file_explorer_query, &path_query, NULL, NULL, NULL);

            push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

            for (int row = 0; row < draw_row_count; row++) {
                int list_index = first_item_index + row;
                int file_index = file_explorer_filtered_entries.data[list_index];

                if (file_index < 0 || file_index >= file_explorer_displayed_files->entries.count) continue;

                Folder_File_Entry *entry = &file_explorer_displayed_files->entries.data[file_index];
                bool selected            = (list_index == file_explorer_index);
                int row_y                = list_start_y + row;
                Render_Style row_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
                const int marker_columns = 3;
                const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

                if (selected) {
                    push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
                }

                push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

                Fuzzy_Match_Positions positions = { 0 };
                String basename                 = get_path_basename(entry->relative_path);

                fuzzy_match_file_path_with_positions(entry->relative_path, basename, path_query, NULL, &positions);
                render_fuzzy_highlighted_file_path(command_buffer, start_x + 1 + marker_columns, row_y, MAX(0, inner_width - marker_columns - 1), entry->relative_path, RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, row_style, &positions);
            }

            push_end_scroll_region_command(command_buffer);
        }
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index               = first_item_index + row;
            File_Tree_Entry *entry       = &file_tree_entries.data[list_index];
            bool selected                = (list_index == file_explorer_index);
            int row_y                    = list_start_y + row;
            Render_Style row_style       = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style directory_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_TITLE;
            const int marker_columns     = 3;
            const char *marker           = selected ? " \xe2\x96\xb8 " : "   ";

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

            int available_columns = MAX(0, inner_width - marker_columns - 1);
            int indent_columns    = MIN(available_columns, entry->depth * 2);
            int cursor_column_x   = start_x + 1 + marker_columns + indent_columns;
            int remaining         = MAX(0, available_columns - indent_columns);

            if (remaining >= 2) {
                if (entry->is_directory) {
                    const char *icon = entry->is_expanded ? "\xe2\x96\xbe " : "\xe2\x96\xb8 ";
                    push_cstring_command(command_buffer, cursor_column_x, row_y, directory_style, icon);
                }

                cursor_column_x += 2;
                remaining       -= 2;
            } else {
                remaining = 0;
            }

            if (remaining > 0) {
                String entry_label = string_new_with_capacity_and_allocator(entry->name.count + 2, temporary_allocator);
                string_append(&entry_label, entry->name);

                if (entry->is_directory) {
                    string_append_byte(&entry_label, '/');
                }

                int written_columns = 0;
                String visible_name = string_new_with_capacity_and_allocator(remaining + 8, temporary_allocator);

                append_truncated_utf8_text(&visible_name, entry_label, 0, remaining, &written_columns);
                push_temporary_text_command(command_buffer, cursor_column_x, row_y, entry->is_directory ? directory_style : row_style, visible_name);
            }
        }

        push_end_scroll_region_command(command_buffer);
    }

    if (entry_count > viewport_rows) {
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, entry_count, file_explorer_scroll.position);
    }

    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Arrows: Navigate   Enter: Open   Esc: Close");
}

String left_truncate_utf8_temporary(String text, int maximum_columns) {
    if (maximum_columns <= 0) {
        return (String) { 0 };
    }

    int total_columns = count_utf8_display_columns(text, 0, text.count);

    if (total_columns <= maximum_columns) {
        return text;
    }

    if (maximum_columns <= 3) {
        return slice(string_from_constant_cstring("..."), 0, maximum_columns);
    }

    int target_columns  = maximum_columns - 3;
    int skipped_columns = 0;
    int start_byte      = 0;

    while (start_byte < text.count && total_columns - skipped_columns > target_columns) {
        int span = utf8_character_byte_count(text, start_byte);

        if (span <= 0) {
            span = 1;
        }

        skipped_columns += utf8_character_display_width(text, start_byte, span);
        start_byte      += span;
    }

    String remainder = slice(text, start_byte, text.count - start_byte);
    String result    = string_new_with_capacity_and_allocator(3 + remainder.count, temporary_allocator);

    string_append_cstring(&result, "...");
    string_append(&result, remainder);

    return result;
}

void render_open_folder_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    String current_directory = (folder_dialog_display_directory.count > 0) ? folder_dialog_display_directory : folder_dialog_directory;
    String display_directory = format_directory_for_display_temporary(current_directory);
    int maximum_path_columns = MAX(12, get_dialog_width(48) - 30);
    String truncated_path    = left_truncate_utf8_temporary(display_directory, maximum_path_columns);
    String title_string      = string_new_with_capacity_and_allocator(32 + truncated_path.count, temporary_allocator);

    string_append_cstring(&title_string, "Open Folder \xe2\x80\x94 ");
    string_append(&title_string, truncated_path);

    char *title_cstring = to_cstring_with_allocator(title_string, temporary_allocator);

    List_Dialog_Geometry geometry = { 0 };

    if (!begin_list_dialog_frame(command_buffer, title_cstring, NULL, " Folder: ", NULL, "Type to filter folders or enter path...", &folder_dialog_text_input, folder_dialog_entries.count, &folder_dialog_index, &folder_dialog_scroll, true, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    String filter = { 0 };

    parse_folder_dialog_query(folder_dialog_query, NULL, &filter, NULL, NULL);

    if (folder_dialog_entries.count == 0) {
        const char *empty_message = "(empty folder)";

        if (!folder_dialog_directory_readable) {
            empty_message = "(directory not found)";
        } else if (filter.count > 0) {
            empty_message = "(no matching folders)";
        }

        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, empty_message);
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index               = first_item_index + row;
            Folder_Dialog_Entry *entry   = &folder_dialog_entries.data[list_index];
            bool selected                = (list_index == folder_dialog_index);
            int row_y                    = list_start_y + row;
            Render_Style row_style       = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style directory_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_TITLE;
            Render_Style hint_style      = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
            const int marker_columns     = 3;
            const char *marker           = selected ? " \xe2\x96\xb8 " : "   ";

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

            int available_columns = MAX(0, inner_width - marker_columns - 1);
            int cursor_column_x   = start_x + 1 + marker_columns;

            if (entry->kind == FOLDER_DIALOG_ENTRY_CURRENT || entry->kind == FOLDER_DIALOG_ENTRY_PARENT) {
                const char *entry_text = (entry->kind == FOLDER_DIALOG_ENTRY_CURRENT) ? "./" : "../";
                const char *hint_text  = (entry->kind == FOLDER_DIALOG_ENTRY_CURRENT) ? "  (open current folder)" : "  (parent folder)";
                int entry_columns      = 2 + (entry->kind == FOLDER_DIALOG_ENTRY_PARENT ? 1 : 0);

                if (available_columns >= entry_columns) {
                    push_cstring_command(command_buffer, cursor_column_x, row_y, directory_style, entry_text);
                    cursor_column_x   += entry_columns;
                    available_columns -= entry_columns;
                }

                if (available_columns > 0) {
                    String hint_string  = string_from_constant_cstring((char *)hint_text);
                    int written_columns = 0;
                    String visible_hint = string_new_with_capacity_and_allocator(available_columns + 8, temporary_allocator);

                    append_truncated_utf8_text(&visible_hint, hint_string, 0, available_columns, &written_columns);
                    push_temporary_text_command(command_buffer, cursor_column_x, row_y, hint_style, visible_hint);
                }

                continue;
            }

            if (available_columns >= 2) {
                push_cstring_command(command_buffer, cursor_column_x, row_y, directory_style, "\xe2\x96\xb8 ");
                cursor_column_x   += 2;
                available_columns -= 2;
            } else {
                available_columns = 0;
            }

            if (available_columns > 0) {
                String entry_label = string_new_with_capacity_and_allocator(entry->name.count + 2, temporary_allocator);

                string_append(&entry_label, entry->name);
                string_append_byte(&entry_label, '/');

                if (filter.count > 0) {
                    Fuzzy_Match_Positions positions = { 0 };

                    fuzzy_match_file_path_with_positions(entry_label, entry->name, filter, NULL, &positions);
                    render_fuzzy_highlighted_file_path(command_buffer, cursor_column_x, row_y, available_columns, entry_label, RENDER_STYLE_DIALOG_MUTED, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, row_style, &positions);
                } else {
                    int written_columns = 0;
                    String visible_name = string_new_with_capacity_and_allocator(available_columns + 8, temporary_allocator);

                    append_truncated_utf8_text(&visible_name, entry_label, 0, available_columns, &written_columns);
                    push_temporary_text_command(command_buffer, cursor_column_x, row_y, directory_style, visible_name);
                }
            }
        }

        push_end_scroll_region_command(command_buffer);
    }

    if (folder_dialog_entries.count > viewport_rows) {
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, folder_dialog_entries.count, folder_dialog_scroll.position);
    }

    if (folder_dialog_error.count > 0) {
        char *error_cstring = to_cstring_with_allocator(folder_dialog_error, temporary_allocator);
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_TITLE, error_cstring);
    } else {
        render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Right/Left: Browse   Enter: Open   Esc: Close");
    }
}

void render_find_in_folder_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    bool has_matches        = (search_query.count > 0 && folder_search_matches.count > 0);
    int displayed_count     = has_matches ? folder_search_matches.count : 0;
    bool folder_searching   = (folder_search_indexing || folder_search_in_progress);
    char compact_status[40] = "";
    char badge[40]          = "";

    if (search_query.count > 0) {
        format_search_count_badge(folder_searching, search_match_count, search_match_index, search_matches_truncated, badge, (int)sizeof(badge), compact_status, (int)sizeof(compact_status));
    } else if (folder_search_indexing) {
        snprintf(badge, sizeof(badge), "Indexing...");
    }

    List_Dialog_Geometry geometry = { 0 };
    if (!begin_list_dialog_frame(command_buffer, "Find in Folder", (badge[0] != '\0') ? badge : NULL, " Find folder: ", compact_status, "Type to search across all files in folder...", &search_text_input, displayed_count, &folder_search_selected_index, &folder_search_scroll, false, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    render_search_option_badges(command_buffer, start_x + 1 + inner_width - 1, start_y + 1, start_x + 10);

    if (search_query.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "Enter search text to see matches across folder");
    } else if (folder_search_matches.count == 0) {
        const char *empty_message = folder_searching ? "Searching..." : "(no matches)";
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, empty_message);
    } else {
        const int marker_columns   = 3;
        const int column_gap       = 2;
        int content_width          = MAX(0, inner_width - marker_columns);
        int usable_width           = MAX(0, content_width - 1);
        int maximum_location_width = compute_maximum_search_location_width(usable_width, column_gap);

        if (cached_find_in_folder_match_count != folder_search_matches.count || cached_find_in_folder_maximum_width_limit != maximum_location_width) {
            int computed_width = 0;

            for (int i = 0; i < folder_search_matches.count; i++) {
                Folder_Search_Match *match = &folder_search_matches.data[i];
                int candidate_width        = count_utf8_display_columns(match->display_path, 0, match->display_path.count) + 1 + count_decimal_digits(match->y + 1);

                if (candidate_width > computed_width) {
                    computed_width = MIN(maximum_location_width, candidate_width);
                    if (computed_width == maximum_location_width) break;
                }
            }

            cached_find_in_folder_location_width      = computed_width;
            cached_find_in_folder_match_count         = folder_search_matches.count;
            cached_find_in_folder_maximum_width_limit = maximum_location_width;
        }

        int location_column_width = cached_find_in_folder_location_width;

        int preview_start_x   = start_x + 1 + marker_columns + location_column_width + column_gap;
        int preview_available = MAX(0, usable_width - location_column_width - column_gap);

        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int match_index            = first_item_index + row;
            Folder_Search_Match *match = &folder_search_matches.data[match_index];
            bool selected              = (match_index == folder_search_selected_index);
            String line                = match->line_preview;
            int row_y                  = list_start_y + row;
            Render_Style row_style     = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style muted_style   = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
            const char *marker         = selected ? " \xe2\x96\xb8 " : "   ";

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, row_style, marker);

            String location_text = format_aligned_search_location(match->display_path, match->y + 1, location_column_width);

            push_temporary_text_command(command_buffer, start_x + 1 + marker_columns, row_y, muted_style, location_text);

            int preview_start               = compute_match_preview_start(line, match->preview_match_x, match->length, preview_available);
            const Syntax_Definition *syntax = settings.syntax_highlighting ? match->syntax : NULL;

            render_dialog_line_preview(command_buffer, preview_start_x, row_y, line, preview_start, preview_available, syntax, match->syntax_state, row_style);
        }

        push_end_scroll_region_command(command_buffer);
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, folder_search_matches.count, folder_search_scroll.position);
    }

    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Up/Down: Move   Enter: Jump   Esc: Close");
}

void render_set_syntax_dialog(Draw_Command_Buffer *command_buffer, int *output_cursor_x, int *output_cursor_y) {
    List_Dialog_Geometry geometry = { 0 };

    if (!begin_list_dialog_frame(command_buffer, "Set Syntax", NULL, " Syntax: ", NULL, "Type to filter languages...", &set_syntax_dialog_text_input, set_syntax_dialog_entries.count, &set_syntax_dialog_index, &set_syntax_dialog_scroll, true, &geometry, output_cursor_x, output_cursor_y)) {
        return;
    }

    int start_x            = geometry.start_x;
    int start_y            = geometry.start_y;
    int box_width          = geometry.box_width;
    int box_height         = geometry.box_height;
    int inner_width        = geometry.inner_width;
    int list_start_y       = geometry.list_start_y;
    int viewport_rows      = geometry.viewport_rows;
    int first_item_index   = geometry.first_item_index;
    int draw_row_count     = geometry.draw_row_count;
    float32 sub_row_offset = geometry.sub_row_offset;

    Buffer *active_buffer = (buffers.count > 0) ? get_current_buffer() : NULL;
    const char *active_name = active_buffer ? get_buffer_syntax_name(active_buffer) : "Plain Text";

    if (set_syntax_dialog_entries.count == 0) {
        push_cstring_command(command_buffer, start_x + 4, list_start_y, RENDER_STYLE_DIALOG_MUTED, "(no matching languages)");
    } else {
        push_begin_scroll_region_command(command_buffer, start_x + 1, list_start_y, inner_width, viewport_rows, RENDER_STYLE_DIALOG_BACKGROUND, sub_row_offset);

        for (int row = 0; row < draw_row_count; row++) {
            int list_index           = first_item_index + row;
            int entry_value          = set_syntax_dialog_entries.data[list_index];
            bool selected            = (list_index == set_syntax_dialog_index);
            int row_y                = list_start_y + row;
            Render_Style style       = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;
            Render_Style muted_style = selected ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_MUTED;
            const int marker_columns = 3;
            const char *marker       = selected ? " \xe2\x96\xb8 " : "   ";

            const char *label = "Plain Text";
            bool is_current   = false;

            if (entry_value == -1) {
                label      = "Auto-detect";
                is_current = (active_buffer != NULL && !active_buffer->syntax_override_active);
            } else if (entry_value == -2) {
                label      = "Plain Text";
                is_current = (active_buffer != NULL && active_buffer->syntax_override_active && active_buffer->override_syntax_definition == NULL);
            } else {
                label      = get_syntax_definition_name(entry_value);
                is_current = (active_buffer != NULL && active_buffer->syntax_override_active && strcmp(active_name, label) == 0);
            }

            if (selected) {
                push_dialog_selected_row_command(command_buffer, start_x + 1, row_y, inner_width, RENDER_STYLE_DIALOG_SELECTED);
            }

            push_cstring_command(command_buffer, start_x + 1, row_y, style, marker);

            const char *badge       = is_current ? "[ active ]  " : "";
            int badge_length        = (int)strlen(badge);
            int maximum_label_width = MAX(0, inner_width - marker_columns - badge_length - 1);
            String label_string     = string_from_constant_cstring(label);

            if (set_syntax_dialog_query.count > 0) {
                Fuzzy_Match_Positions positions = { 0 };

                fuzzy_match_bytes_with_positions(label_string.data, label_string.count, set_syntax_dialog_query.data, set_syntax_dialog_query.count, &positions);
                render_fuzzy_highlighted_text(command_buffer, start_x + 1 + marker_columns, row_y, maximum_label_width, label_string, RENDER_STYLE_DIALOG_BACKGROUND, RENDER_STYLE_DIALOG_TITLE, style, &positions);
            } else {
                int written_columns  = 0;
                String visible_label = string_new_with_capacity_and_allocator(maximum_label_width * 4 + 4, temporary_allocator);

                append_truncated_utf8_text(&visible_label, label_string, 0, maximum_label_width, &written_columns);
                push_temporary_text_command(command_buffer, start_x + 1 + marker_columns, row_y, style, visible_label);
            }

            if (badge_length > 0) {
                push_cstring_command(command_buffer, start_x + 1 + inner_width - badge_length, row_y, muted_style, badge);
            }
        }

        push_end_scroll_region_command(command_buffer);
        render_dialog_scrollbar(command_buffer, start_x + box_width - 1, list_start_y, viewport_rows, set_syntax_dialog_entries.count, set_syntax_dialog_scroll.position);
    }

    render_centered_text(command_buffer, start_x + 1, start_y + box_height - 2, inner_width, RENDER_STYLE_DIALOG_MUTED, "Up/Down: Move   Enter: Apply   Esc: Close");
}

Draw_Command_Buffer build_frame_draw_commands(void) {
    active_dialog_layout       = (Dialog_Layout) { 0 };
    editor_view_scrollbars[0]  = (Editor_Scrollbar_Layout) { 0 };
    editor_view_scrollbars[1]  = (Editor_Scrollbar_Layout) { 0 };
    scroll();

    Draw_Command_Buffer command_buffer = draw_command_buffer_new(window_width, window_height);

    push_clear_command(&command_buffer, RENDER_STYLE_NORMAL);
    render_views(&command_buffer);

    if (editor_mode == MODE_CONFIRM_QUIT) {
        render_quit_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_CONFIRM_OPEN_FOLDER) {
        render_confirm_open_folder_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_CONFIRM_CLOSE) {
        render_close_buffer_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_CONFIRM_EXTERNAL_CHANGE) {
        render_external_change_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_CONFIRM_OVERWRITE) {
        render_confirm_overwrite_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_ERROR_DIALOG) {
        render_error_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_SETTINGS) {
        render_settings_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else if (editor_mode == MODE_BUFFER_INFO) {
        render_buffer_info_dialog(&command_buffer);
        push_cursor_command(&command_buffer, 0, 0, false);
    } else {
        int cursor_x        = 0;
        int cursor_y        = 0;
        bool cursor_visible = true;

        if (editor_mode == MODE_FIND) {
            render_find_box(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_FIND_LIST) {
            render_find_list_box(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_FIND_IN_BUFFERS) {
            render_find_in_buffers_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_FIND_IN_FOLDER) {
            render_find_in_folder_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_BUFFER_LIST) {
            render_buffer_list_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_FILE_EXPLORER) {
            render_file_explorer_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_OPEN_FOLDER) {
            render_open_folder_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_SAVE_AS) {
            render_save_as_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_ACTIONS) {
            render_actions_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_KEYBINDINGS) {
            render_keybindings_dialog(&command_buffer, &cursor_x, &cursor_y);
            cursor_visible = (keybindings_capture == KEYBINDING_CAPTURE_NONE);
        } else if (editor_mode == MODE_SET_SYNTAX) {
            render_set_syntax_dialog(&command_buffer, &cursor_x, &cursor_y);
        } else if (editor_mode == MODE_GOTO_LINE) {
            render_goto_line_box(&command_buffer, &cursor_x, &cursor_y);
        } else {
            Buffer *active                  = get_current_buffer();
            View_Buffer_State *active_state = get_current_view_state();
            int active_start_x              = 0;
            int active_width                = window_width;
            get_view_bounds(current_view, &active_start_x, &active_width);
            int gutter_width                = get_gutter_width_for_width(active, active_width);
            int content_height              = get_view_content_height();
            int text_width                  = MAX(1, active_width - gutter_width);
            cursor_y                        = active_state->screen_y;
            cursor_x                        = active_start_x + gutter_width + active_state->screen_x;
            bool cursor_in_partial_bottom   = (active_state->screen_y == content_height && active_renderer_supports_smooth_scroll() && active_state->visual_row_fraction > 0.0001);
            cursor_visible                  = (active_state->screen_y >= 0 && (active_state->screen_y < content_height || cursor_in_partial_bottom) && active_state->screen_x >= 0 && active_state->screen_x < text_width);
        }

        push_cursor_command(&command_buffer, cursor_x, cursor_y, cursor_visible);
    }

    return command_buffer;
}

void render_one_frame(const Renderer *renderer) {
    assert(renderer != NULL && renderer->present != NULL);

    Draw_Command_Buffer command_buffer = build_frame_draw_commands();
    renderer->present(&command_buffer);
}
