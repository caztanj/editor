#define TERMINAL_CELL_MAXIMUM_BYTES 12

typedef struct terminal_cell {
    u8 bytes[TERMINAL_CELL_MAXIMUM_BYTES];
    u8 byte_count;
    u8 style;
    u8 background_style;
    bool has_background_style;
    bool line_highlighted;
} Terminal_Cell;

_Static_assert(sizeof(Terminal_Cell) == 17, "Terminal_Cell must not contain padding bytes");

typedef struct terminal_surface {
    Terminal_Cell *cells;
    int width;
    int height;
    Surface_Clip_Rect clip;
    int cursor_x;
    int cursor_y;
    bool cursor_visible;
} Terminal_Surface;

Theme_Style terminal_theme_style_for_render_style(const Theme *theme, Render_Style style) {
    if (style < RENDER_STYLE_COUNT) {
        return theme->styles[style];
    }

    return theme->styles[RENDER_STYLE_NORMAL];
}

void terminal_surface_clear_orphaned_wide_neighbor(Terminal_Surface *surface, int x, int y) {
    if (x < 0 || x >= surface->width || y < 0 || y >= surface->height) return;

    Terminal_Cell *row = &surface->cells[y * surface->width];

    if (row[x].byte_count == 0 && x > 0) {
        Terminal_Cell *left = &row[x - 1];

        memset(left->bytes, 0, sizeof(left->bytes));
        left->bytes[0]   = ' ';
        left->byte_count = 1;
    }

    if (x + 1 < surface->width && row[x + 1].byte_count == 0) {
        Terminal_Cell *right = &row[x + 1];

        memset(right->bytes, 0, sizeof(right->bytes));
        right->bytes[0]   = ' ';
        right->byte_count = 1;
    }
}

void terminal_surface_set_cell_with_background(Terminal_Surface *surface, int x, int y, const u8 *bytes, int byte_count, Render_Style style, bool has_background_style, Render_Style background_style) {
    if (x < 0 || x >= surface->width || y < 0 || y >= surface->height) return;

    if (!surface_clip_contains(&surface->clip, x, y)) return;

    terminal_surface_clear_orphaned_wide_neighbor(surface, x, y);

    Terminal_Cell *cell = &surface->cells[y * surface->width + x];
    int clamped_count   = MIN(MAX(0, byte_count), TERMINAL_CELL_MAXIMUM_BYTES);

    for (int i = 0; i < clamped_count; i++) {
        cell->bytes[i] = bytes[i];
    }

    for (int i = clamped_count; i < TERMINAL_CELL_MAXIMUM_BYTES; i++) {
        cell->bytes[i] = 0;
    }

    cell->byte_count           = (u8)clamped_count;
    cell->style                = (u8)style;
    cell->has_background_style = has_background_style;
    cell->background_style     = has_background_style ? (u8)background_style : RENDER_STYLE_NORMAL;
    cell->line_highlighted     = false;
}

void terminal_surface_set_cell(Terminal_Surface *surface, int x, int y, const u8 *bytes, int byte_count, Render_Style style) {
    terminal_surface_set_cell_with_background(surface, x, y, bytes, byte_count, style, false, RENDER_STYLE_NORMAL);
}

void terminal_surface_set_ascii(Terminal_Surface *surface, int x, int y, u8 byte, Render_Style style) {
    terminal_surface_set_cell(surface, x, y, &byte, 1, style);
}

void terminal_surface_set_utf8_cstring(Terminal_Surface *surface, int x, int y, const char *glyph, Render_Style style) {
    terminal_surface_set_cell(surface, x, y, (const u8 *)glyph, (int)strlen(glyph), style);
}

bool terminal_cell_is_vertical_border(const Terminal_Cell *cell) {
    return surface_bytes_are_vertical_border(cell->bytes, (int)cell->byte_count);
}

void terminal_surface_clear(Terminal_Surface *surface, Render_Style style) {
    int total_cells = surface->width * surface->height;
    if (total_cells <= 0) return;

    Terminal_Cell fill_cell = {
        .bytes                = { ' ', 0, 0, 0 },
        .byte_count           = 1,
        .style                = (u8)style,
        .background_style     = RENDER_STYLE_NORMAL,
        .has_background_style = false,
        .line_highlighted     = false,
    };

    int seed_count = MIN(total_cells, 64);
    for (int i = 0; i < seed_count; i++) {
        surface->cells[i] = fill_cell;
    }

    int filled = seed_count;
    while (filled < total_cells) {
        int chunk = MIN(filled, total_cells - filled);
        memcpy(&surface->cells[filled], surface->cells, sizeof(Terminal_Cell) * (size_t)chunk);
        filled += chunk;
    }
}

void terminal_surface_fill_rectangle(Terminal_Surface *surface, int start_x, int start_y, int width, int height, Render_Style style) {
    for (int y = start_y; y < start_y + height; y++) {
        for (int x = start_x; x < start_x + width; x++) {
            terminal_surface_set_ascii(surface, x, y, ' ', style);
        }
    }
}

void terminal_surface_draw_box_border(Terminal_Surface *surface, int start_x, int start_y, int width, int height, Render_Style style) {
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

            const char *glyph = surface_box_border_glyph(x, y, start_x, start_y, right_x, bottom_y);

            terminal_surface_set_utf8_cstring(surface, x, y, glyph, style);
        }
    }
}

void terminal_surface_draw_horizontal_line(Terminal_Surface *surface, int start_x, int y, int width, Render_Style style) {
    if (y < 0 || y >= surface->height || width <= 0) return;

    for (int offset = 0; offset < width; offset++) {
        int x             = start_x + offset;
        bool existing_is_border = false;

        if (x >= 0 && x < surface->width) {
            existing_is_border = terminal_cell_is_vertical_border(&surface->cells[y * surface->width + x]);
        }

        const char *glyph = surface_horizontal_line_glyph(offset, width, existing_is_border);

        terminal_surface_set_utf8_cstring(surface, x, y, glyph, style);
    }
}

void terminal_surface_draw_vertical_line(Terminal_Surface *surface, int x, int start_y, int height, Render_Style style) {
    for (int offset = 0; offset < height; offset++) {
        terminal_surface_set_utf8_cstring(surface, x, start_y + offset, "\xe2\x94\x82", style);
    }
}

void terminal_surface_dim_backdrop(Terminal_Surface *surface) {
    int total_cells = surface->width * surface->height;

    for (int i = 0; i < total_cells; i++) {
        Terminal_Cell *cell = &surface->cells[i];

        cell->has_background_style = false;
        cell->background_style     = RENDER_STYLE_NORMAL;
        cell->line_highlighted     = false;

        bool is_empty_normal = surface_is_backdrop_empty_cell(cell->style, (int)cell->byte_count, cell->bytes[0]);

        if (!is_empty_normal) {
            cell->style = RENDER_STYLE_DIM;
        }
    }
}

void terminal_surface_highlight_line(Terminal_Surface *surface, int start_x, int y, int width) {
    if (y < 0 || y >= surface->height || width <= 0) return;

    for (int x = start_x; x < start_x + width; x++) {
        if (x < 0 || x >= surface->width) continue;

        if (!surface_clip_contains(&surface->clip, x, y)) continue;

        Terminal_Cell *cell = &surface->cells[y * surface->width + x];

        if (surface_style_allows_line_highlight(cell->style)) {
            cell->line_highlighted = true;
        }
    }
}

Theme_Style terminal_resolve_cell_style(const Theme *theme, const Terminal_Cell *cell) {
    return theme_resolve_layered_style(theme, cell->style, cell->has_background_style, cell->background_style, cell->line_highlighted);
}

void terminal_surface_draw_shadow(Terminal_Surface *surface, const Theme *theme, int start_x, int start_y, int width, int height, Render_Style style) {
    if (width <= 0 || height <= 0) return;

    Theme_Style shadow_style = terminal_theme_style_for_render_style(theme, style);
    const char *shadow_glyph = (shadow_style.background.kind != THEME_COLOR_DEFAULT) ? " " : "\xe2\x96\x91";

    int right_shadow_x = start_x + width;

    for (int y = start_y + 1; y < start_y + height; y++) {
        terminal_surface_set_utf8_cstring(surface, right_shadow_x, y, shadow_glyph, style);
    }

    int bottom_shadow_y = start_y + height;

    for (int x = start_x + 1; x <= start_x + width; x++) {
        terminal_surface_set_utf8_cstring(surface, x, bottom_shadow_y, shadow_glyph, style);
    }
}

void terminal_surface_draw_text(Terminal_Surface *surface, int start_x, int y, String text, Render_Style style, bool has_background_style, Render_Style background_style) {
    if (y < 0 || y >= surface->height || text.count <= 0) return;

    int min_x = 0;
    int max_x = surface->width;

    if (!surface_clip_horizontal_bounds(&surface->clip, y, surface->width, &min_x, &max_x)) return;
    if (start_x >= max_x) return;

    u8 resolved_background_style = has_background_style ? (u8)background_style : RENDER_STYLE_NORMAL;
    Terminal_Cell *row           = &surface->cells[y * surface->width];
    int byte_index               = 0;
    int column                   = 0;
    int last_written_cell_x      = -1;

    while (byte_index < text.count) {
        int x = start_x + column;

        if (x >= max_x) break;

        u8 first_byte = text.data[byte_index];

        if (first_byte < 0x80) {
            if (x >= min_x) {
                terminal_surface_clear_orphaned_wide_neighbor(surface, x, y);

                u8 ch  = (first_byte < 32 || first_byte == 127) ? ' ' : first_byte;
                row[x] = (Terminal_Cell) {
                    .bytes                = { ch },
                    .byte_count           = 1,
                    .style                = (u8)style,
                    .background_style     = resolved_background_style,
                    .has_background_style = has_background_style,
                    .line_highlighted     = false,
                };

                last_written_cell_x = x;
            } else {
                last_written_cell_x = -1;
            }

            byte_index += 1;
            column     += 1;
            continue;
        }

        int span = utf8_character_byte_count(text, byte_index);

        if (span <= 0) break;

        int display_width = utf8_character_display_width(text, byte_index, span);

        if (display_width == 0) {
            if (last_written_cell_x >= min_x && last_written_cell_x < max_x) {
                Terminal_Cell *target_cell = &row[last_written_cell_x];

                if ((int)target_cell->byte_count + span <= TERMINAL_CELL_MAXIMUM_BYTES) {
                    for (int offset = 0; offset < span; offset++) {
                        target_cell->bytes[target_cell->byte_count++] = text.data[byte_index + offset];
                    }
                }
            }

            byte_index += span;
            continue;
        }

        if (display_width == 2) {
            if (x + 1 >= max_x) {
                if (x >= min_x) {
                    terminal_surface_set_cell_with_background(surface, x, y, (const u8 *)" ", 1, style, has_background_style, background_style);
                }

                break;
            }

            if (x >= min_x) {
                terminal_surface_set_cell_with_background(surface, x, y, text.data + byte_index, span, style, has_background_style, background_style);
                terminal_surface_clear_orphaned_wide_neighbor(surface, x + 1, y);

                row[x + 1] = (Terminal_Cell) {
                    .bytes                = { 0 },
                    .byte_count           = 0,
                    .style                = (u8)style,
                    .background_style     = resolved_background_style,
                    .has_background_style = has_background_style,
                    .line_highlighted     = false,
                };

                last_written_cell_x = x;
            } else if (x + 1 >= min_x) {
                terminal_surface_set_cell_with_background(surface, x + 1, y, (const u8 *)" ", 1, style, has_background_style, background_style);
                last_written_cell_x = -1;
            } else {
                last_written_cell_x = -1;
            }

            byte_index += span;
            column     += 2;
            continue;
        }

        if (x >= min_x) {
            terminal_surface_set_cell_with_background(surface, x, y, text.data + byte_index, span, style, has_background_style, background_style);
            last_written_cell_x = x;
        } else {
            last_written_cell_x = -1;
        }

        byte_index += span;
        column     += 1;
    }
}

void terminal_append_unsigned_integer(String *output, int value) {
    unsigned int remaining = (value < 0) ? 0u : (unsigned int)value;

    char digits[16];
    int  digit_count = 0;

    do {
        digits[digit_count++] = (char)('0' + (remaining % 10u));
        remaining /= 10u;
    } while (remaining > 0u);

    string_ensure_capacity(output, output->count + digit_count);

    for (int i = digit_count - 1; i >= 0; i--) {
        output->data[output->count++] = (u8)digits[i];
    }
}

void terminal_append_cursor_position(String *output, int x, int y) {
    string_append_bytes(output, "\x1b[", 2);
    terminal_append_unsigned_integer(output, y + 1);
    string_append_byte(output, ';');
    terminal_append_unsigned_integer(output, x + 1);
    string_append_byte(output, 'H');
}

void terminal_append_color_parameters(String *output, Theme_Color color, bool is_background, bool leading_semicolon) {
    if (color.kind == THEME_COLOR_DEFAULT) {
        if (leading_semicolon) string_append_byte(output, ';');
        string_append_bytes(output, is_background ? "49" : "39", 2);
        return;
    }

    if (color.kind == THEME_COLOR_ANSI) {
        if (leading_semicolon) string_append_byte(output, ';');
        terminal_append_unsigned_integer(output, (int)color.ansi_code);

        return;
    }

    if (color.kind == THEME_COLOR_RGB) {
        if (leading_semicolon) string_append_byte(output, ';');
        string_append_bytes(output, is_background ? "48;2;" : "38;2;", 5);
        terminal_append_unsigned_integer(output, (int)color.red);
        string_append_byte(output, ';');
        terminal_append_unsigned_integer(output, (int)color.green);
        string_append_byte(output, ';');
        terminal_append_unsigned_integer(output, (int)color.blue);
    }
}

void terminal_append_style_transition(String *output, Theme_Style *current_style, bool *has_current_style, Theme_Style target_style) {
    if (*has_current_style && theme_styles_equal(*current_style, target_style)) return;

    if (!*has_current_style ||
        (!target_style.bold && !target_style.dim && !target_style.inverted &&
         target_style.foreground.kind == THEME_COLOR_DEFAULT &&
         target_style.background.kind == THEME_COLOR_DEFAULT)) {
        string_append_cstring(output, "\x1b[0");

        if (target_style.bold) {
            string_append_cstring(output, ";1");
        }

        if (target_style.dim) {
            string_append_cstring(output, ";2");
        }

        if (target_style.inverted) {
            string_append_cstring(output, ";7");
        }

        if (target_style.foreground.kind != THEME_COLOR_DEFAULT) {
            terminal_append_color_parameters(output, target_style.foreground, false, true);
        }

        if (target_style.background.kind != THEME_COLOR_DEFAULT) {
            terminal_append_color_parameters(output, target_style.background, true, true);
        }

        string_append_byte(output, 'm');

        *current_style     = target_style;
        *has_current_style = true;
        return;
    }

    string_append_bytes(output, "\x1b[", 2);
    bool has_parameter = false;

    bool intensity_turned_off = (current_style->bold && !target_style.bold) || (current_style->dim && !target_style.dim);
    if (intensity_turned_off) {
        string_append_bytes(output, "22", 2);
        has_parameter = true;

        if (target_style.bold) {
            string_append_bytes(output, ";1", 2);
        }

        if (target_style.dim) {
            string_append_bytes(output, ";2", 2);
        }
    } else {
        if (!current_style->bold && target_style.bold) {
            string_append_byte(output, '1');
            has_parameter = true;
        }

        if (!current_style->dim && target_style.dim) {
            if (has_parameter) string_append_byte(output, ';');
            string_append_byte(output, '2');
            has_parameter = true;
        }
    }

    if (current_style->inverted != target_style.inverted) {
        if (has_parameter) string_append_byte(output, ';');
        string_append_cstring(output, target_style.inverted ? "7" : "27");
        has_parameter = true;
    }

    if (!theme_colors_equal(current_style->foreground, target_style.foreground)) {
        terminal_append_color_parameters(output, target_style.foreground, false, has_parameter);
        has_parameter = true;
    }

    if (!theme_colors_equal(current_style->background, target_style.background)) {
        terminal_append_color_parameters(output, target_style.background, true, has_parameter);
        has_parameter = true;
    }

    string_append_byte(output, 'm');

    *current_style = target_style;
}

Terminal_Cell *terminal_current_cells  = NULL;
Terminal_Cell *terminal_previous_cells = NULL;

int terminal_previous_width  = 0;
int terminal_previous_height = 0;

const Theme *terminal_previous_theme = NULL;

bool terminal_previous_valid          = false;
int  terminal_previous_cursor_x       = -1;
int  terminal_previous_cursor_y       = -1;
bool terminal_previous_cursor_visible = false;

bool terminal_renderer_initialize(void) {
    enable_raw_mode();

    terminal_previous_valid          = false;
    terminal_previous_cursor_x       = -1;
    terminal_previous_cursor_y       = -1;
    terminal_previous_cursor_visible = false;

    return true;
}

void terminal_renderer_shutdown(void) {
    memory_free(default_allocator, terminal_current_cells);
    memory_free(default_allocator, terminal_previous_cells);

    terminal_current_cells           = NULL;
    terminal_previous_cells          = NULL;
    terminal_previous_width          = 0;
    terminal_previous_height         = 0;
    terminal_previous_theme          = NULL;
    terminal_previous_valid          = false;
    terminal_previous_cursor_x       = -1;
    terminal_previous_cursor_y       = -1;
    terminal_previous_cursor_visible = false;

    disable_raw_mode();
}

bool terminal_renderer_get_viewport_size(int *output_width, int *output_height) {
    return platform_terminal_get_window_size(output_width, output_height);
}

bool terminal_renderer_set_clipboard(String text) {
    platform_terminal_set_clipboard(text);
    return true;
}

bool terminal_cells_equal(const Terminal_Cell *left, const Terminal_Cell *right) {
    return memcmp(left, right, sizeof(Terminal_Cell)) == 0;
}

bool terminal_rows_equal(const Terminal_Cell *left, const Terminal_Cell *right, int width) {
    return memcmp(left, right, sizeof(Terminal_Cell) * (size_t)width) == 0;
}

void terminal_apply_draw_command(Terminal_Surface *surface, const Theme *theme, const Draw_Command *command) {
    switch (command->kind) {
        case DRAW_COMMAND_CLEAR:
            terminal_surface_clear(surface, command->style);
            break;

        case DRAW_COMMAND_RECTANGLE:
            terminal_surface_fill_rectangle(surface, command->x, command->y, command->width, command->height, command->style);
            break;

        case DRAW_COMMAND_BOX_BORDER:
            terminal_surface_draw_box_border(surface, command->x, command->y, command->width, command->height, command->style);
            break;

        case DRAW_COMMAND_HORIZONTAL_LINE:
            terminal_surface_draw_horizontal_line(surface, command->x, command->y, command->width, command->style);
            break;

        case DRAW_COMMAND_VERTICAL_LINE:
            terminal_surface_draw_vertical_line(surface, command->x, command->y, command->height, command->style);
            break;

        case DRAW_COMMAND_TEXT:
            terminal_surface_draw_text(surface, command->x, command->y, command->text, command->style, command->has_background_style, command->background_style);
            break;

        case DRAW_COMMAND_DIM_BACKDROP:
            terminal_surface_dim_backdrop(surface);
            break;

        case DRAW_COMMAND_SHADOW:
            terminal_surface_draw_shadow(surface, theme, command->x, command->y, command->width, command->height, command->style);
            break;

        case DRAW_COMMAND_HIGHLIGHT_LINE:
            terminal_surface_highlight_line(surface, command->x, command->y, command->width);
            break;

        case DRAW_COMMAND_SET_CLIP:
        case DRAW_COMMAND_BEGIN_SCROLL_REGION:
            surface->clip = (Surface_Clip_Rect) {
                .x      = command->x,
                .y      = command->y,
                .width  = command->width,
                .height = command->height,
                .active = true,
            };
            break;

        case DRAW_COMMAND_CLEAR_CLIP:
        case DRAW_COMMAND_END_SCROLL_REGION:
            surface->clip.active = false;
            break;

        case DRAW_COMMAND_SET_CURSOR:
            surface->cursor_x       = command->x;
            surface->cursor_y       = command->y;
            surface->cursor_visible = command->cursor_visible;
            break;

        case DRAW_COMMAND_SCROLLBAR: {
            int thumb_offset = 0;
            int thumb_height = 0;

            surface_scrollbar_thumb_geometry(command->height, command->offset_y, command->thumb_height, &thumb_offset, &thumb_height);

            for (int offset = 0; offset < thumb_height; offset++) {
                terminal_surface_set_utf8_cstring(surface, command->x, command->y + thumb_offset + offset, "\xe2\x94\x83", command->style);
            }
        } break;

        case DRAW_COMMAND_DIALOG_PANEL: {
            if (command->dim_backdrop) {
                terminal_surface_dim_backdrop(surface);
            }

            terminal_surface_draw_shadow(surface, theme, command->x, command->y, command->width, command->height, RENDER_STYLE_DIALOG_SHADOW);
            terminal_surface_fill_rectangle(surface, command->x, command->y, command->width, command->height, RENDER_STYLE_DIALOG_BACKGROUND);
            terminal_surface_draw_box_border(surface, command->x, command->y, command->width, command->height, RENDER_STYLE_DIALOG_BORDER);

            int title_end_x = command->x + 2;

            if (command->text.count > 0 && command->width >= 6) {
                String padded_title = string_new_with_capacity_and_allocator(command->text.count + 3, temporary_allocator);

                string_append_byte(&padded_title, ' ');
                string_append(&padded_title, command->text);
                string_append_byte(&padded_title, ' ');

                int written_columns  = 0;
                String clipped_title = string_new_with_capacity_and_allocator(padded_title.count + 1, temporary_allocator);

                append_truncated_utf8_text(&clipped_title, padded_title, 0, command->width - 4, &written_columns);
                terminal_surface_draw_text(surface, command->x + 2, command->y, clipped_title, RENDER_STYLE_DIALOG_TITLE, false, RENDER_STYLE_NORMAL);

                title_end_x = command->x + 2 + written_columns;
            }

            if (command->secondary_text.count > 0 && command->width >= 8) {
                String padded_badge = string_new_with_capacity_and_allocator(command->secondary_text.count + 3, temporary_allocator);

                string_append_byte(&padded_badge, ' ');
                string_append(&padded_badge, command->secondary_text);
                string_append_byte(&padded_badge, ' ');

                int badge_columns = count_utf8_display_columns(padded_badge, 0, padded_badge.count);
                int badge_x       = command->x + command->width - 2 - badge_columns;

                if (badge_x > title_end_x + 1) {
                    terminal_surface_draw_text(surface, badge_x, command->y, padded_badge, RENDER_STYLE_DIALOG_MUTED, false, RENDER_STYLE_NORMAL);
                }
            }
        } break;

        case DRAW_COMMAND_DIALOG_SEPARATOR:
            terminal_surface_draw_horizontal_line(surface, command->x, command->y, command->width, command->style);
            break;

        case DRAW_COMMAND_DIALOG_INPUT_FIELD:
            break;

        case DRAW_COMMAND_DIALOG_SELECTED_ROW:
            terminal_surface_fill_rectangle(surface, command->x, command->y, command->width, 1, command->style);
            break;

        case DRAW_COMMAND_DIALOG_BUTTON: {
            String bracketed = string_new_with_capacity_and_allocator(command->text.count + 5, temporary_allocator);

            string_append_cstring(&bracketed, "[ ");
            string_append(&bracketed, command->text);
            string_append_cstring(&bracketed, " ]");

            Render_Style button_style = command->active ? RENDER_STYLE_DIALOG_SELECTED : RENDER_STYLE_DIALOG_BACKGROUND;

            terminal_surface_draw_text(surface, command->x, command->y, bracketed, button_style, false, RENDER_STYLE_NORMAL);
        } break;

        case DRAW_COMMAND_DIALOG_SETTING_VALUE:
            terminal_surface_draw_text(surface, command->x, command->y, command->text, command->style, false, RENDER_STYLE_NORMAL);
            break;

        case DRAW_COMMAND_STATUS_BAR: {
            int view_start_x = command->x;
            int y            = command->y;
            int view_width   = command->width;

            terminal_surface_fill_rectangle(surface, view_start_x, y, view_width, 1, command->style);

            bool has_margins     = (view_width >= 3);
            int inner_x          = has_margins ? (view_start_x + 1) : view_start_x;
            int inner_width      = has_margins ? (view_width - 2) : view_width;
            String position_text = command->secondary_text;
            int position_length  = position_text.count;

            if (position_length <= inner_width) {
                if (inner_width - position_length >= 2) {
                    const char *status_suffix = "";

                    if (command->status_external_state == 2) {
                        status_suffix = " [deleted]";
                    } else if (command->status_external_state == 1) {
                        status_suffix = " [changed]";
                    }

                    int status_suffix_length = (int)strlen(status_suffix);
                    int dirty_columns        = command->status_dirty ? 1 : 0;
                    int maximum_left_columns = inner_width - position_length - 1;
                    int reserved_suffix      = dirty_columns;
                    bool include_status      = (status_suffix_length > 0 && maximum_left_columns >= status_suffix_length + dirty_columns + 2);

                    if (include_status) {
                        reserved_suffix += status_suffix_length;
                    }

                    String left_text = string_new_with_capacity_and_allocator(maximum_left_columns + 8, temporary_allocator);
                    int name_budget  = maximum_left_columns - reserved_suffix;

                    if (name_budget > 0 && command->text.count > 0) {
                        int name_written = 0;
                        append_truncated_utf8_text(&left_text, command->text, 0, name_budget, &name_written);
                    }

                    if (command->status_dirty && maximum_left_columns >= 1) {
                        string_append_byte(&left_text, '*');
                    }

                    if (include_status) {
                        string_append_cstring(&left_text, status_suffix);
                    }

                    terminal_surface_draw_text(surface, inner_x, y, left_text, command->style, false, RENDER_STYLE_NORMAL);
                }

                terminal_surface_draw_text(surface, inner_x + inner_width - position_length, y, position_text, command->style, false, RENDER_STYLE_NORMAL);
            } else {
                String clipped = (String) { .data = position_text.data, .count = MIN(position_length, inner_width) };
                terminal_surface_draw_text(surface, inner_x, y, clipped, command->style, false, RENDER_STYLE_NORMAL);
            }
        } break;

        case DRAW_COMMAND_SPLIT_DIVIDER:
            terminal_surface_draw_vertical_line(surface, command->x, command->y, command->height, command->style);
            break;
    }
}

void terminal_append_diff_row(String *frame_body, const Theme *theme, const Terminal_Cell *row, const Terminal_Cell *previous_row, int width, int y, Theme_Style *current_style, bool *has_current_style) {
    if (terminal_rows_equal(row, previous_row, width)) return;

    int first_changed_x = -1;
    int last_changed_x  = -1;

    for (int x = 0; x < width; x++) {
        if (!terminal_cells_equal(&row[x], &previous_row[x])) {
            if (first_changed_x == -1) {
                first_changed_x = x;
            }

            last_changed_x = x;
        }
    }

    if (first_changed_x == -1) return;

    if (first_changed_x > 0 && row[first_changed_x].byte_count == 0) {
        first_changed_x -= 1;
    }

    const Terminal_Cell *last_cell = &row[width - 1];
    Theme_Style clear_style        = terminal_resolve_cell_style(theme, last_cell);
    bool can_clear_eol             = !clear_style.inverted && (last_cell->byte_count == 1 && last_cell->bytes[0] == ' ');
    int visible_columns            = width;

    if (can_clear_eol) {
        while (visible_columns > 0 && terminal_cells_equal(&row[visible_columns - 1], last_cell)) {
            visible_columns -= 1;
        }
    }

    bool needs_clear_to_eol = (can_clear_eol && last_changed_x >= visible_columns);
    int emit_end            = needs_clear_to_eol ? visible_columns : (last_changed_x + 1);

    if (!needs_clear_to_eol && emit_end > 0 && emit_end < width && row[emit_end].byte_count == 0) {
        emit_end += 1;
    }

    terminal_append_cursor_position(frame_body, first_changed_x, y);

    for (int x = first_changed_x; x < emit_end; x++) {
        const Terminal_Cell *cell = &row[x];

        if (cell->byte_count == 0) continue;

        Theme_Style cell_style = terminal_resolve_cell_style(theme, cell);

        terminal_append_style_transition(frame_body, current_style, has_current_style, cell_style);
        string_append_bytes(frame_body, cell->bytes, cell->byte_count);
    }

    if (needs_clear_to_eol) {
        terminal_append_style_transition(frame_body, current_style, has_current_style, clear_style);
        string_append_bytes(frame_body, "\x1b[K", 3);
    }
}

void terminal_append_full_row(String *frame_body, const Theme *theme, const Terminal_Cell *row, int width, int y, int height, Theme_Style *current_style, bool *has_current_style) {
    const Terminal_Cell *last_cell = &row[width - 1];
    Theme_Style clear_style        = terminal_resolve_cell_style(theme, last_cell);
    bool can_clear_eol             = !clear_style.inverted && (last_cell->byte_count == 1 && last_cell->bytes[0] == ' ');
    int visible_columns            = width;

    if (can_clear_eol) {
        while (visible_columns > 0 && terminal_cells_equal(&row[visible_columns - 1], last_cell)) {
            visible_columns -= 1;
        }
    }

    for (int x = 0; x < visible_columns; x++) {
        const Terminal_Cell *cell = &row[x];

        if (cell->byte_count == 0) continue;

        Theme_Style cell_style = terminal_resolve_cell_style(theme, cell);

        terminal_append_style_transition(frame_body, current_style, has_current_style, cell_style);
        string_append_bytes(frame_body, cell->bytes, cell->byte_count);
    }

    if (visible_columns < width) {
        terminal_append_style_transition(frame_body, current_style, has_current_style, clear_style);
        string_append_bytes(frame_body, "\x1b[K", 3);
    }

    if (y + 1 < height) {
        string_append_bytes(frame_body, "\r\n", 2);
    }
}

void terminal_renderer_present(const Draw_Command_Buffer *command_buffer) {
    if (command_buffer->viewport_width <= 0 || command_buffer->viewport_height <= 0) return;

    int width          = command_buffer->viewport_width;
    int height         = command_buffer->viewport_height;
    int total_cells    = width * height;
    const Theme *theme = get_active_theme();

    if (terminal_previous_cells == NULL || terminal_current_cells == NULL || terminal_previous_width != width || terminal_previous_height != height) {
        s64 old_bytes = (s64)sizeof(Terminal_Cell) * (s64)terminal_previous_width * (s64)terminal_previous_height;
        s64 new_bytes = (s64)sizeof(Terminal_Cell) * (s64)total_cells;

        terminal_current_cells  = memory_resize(default_allocator, terminal_current_cells, old_bytes, new_bytes);
        terminal_previous_cells = memory_resize(default_allocator, terminal_previous_cells, old_bytes, new_bytes);
    }

    Terminal_Surface surface = {
        .width  = width,
        .height = height,
        .cells  = terminal_current_cells,
    };

    bool starts_with_clear = (command_buffer->commands.count > 0 && command_buffer->commands.data[0].kind == DRAW_COMMAND_CLEAR);

    if (!starts_with_clear) {
        terminal_surface_clear(&surface, RENDER_STYLE_NORMAL);
    }

    for (int i = 0; i < command_buffer->commands.count; i++) {
        terminal_apply_draw_command(&surface, theme, &command_buffer->commands.data[i]);
    }

    bool full_redraw          = (!terminal_previous_valid || terminal_previous_width != width || terminal_previous_height != height || terminal_previous_theme != theme);
    Theme_Style current_style = { 0 };
    bool has_current_style    = false;
    String frame_body         = string_new_uninitialized_with_capacity_and_allocator(MAX(1024, height * 32), temporary_allocator);

    if (full_redraw) {
        string_append_bytes(&frame_body, "\x1b[H", 3);
    }

    for (int y = 0; y < height; y++) {
        const Terminal_Cell *row = &surface.cells[y * width];

        if (!full_redraw) {
            terminal_append_diff_row(&frame_body, theme, row, &terminal_previous_cells[y * width], width, y, &current_style, &has_current_style);
        } else {
            terminal_append_full_row(&frame_body, theme, row, width, y, height, &current_style, &has_current_style);
        }
    }

    int clamped_x       = surface.cursor_visible ? MIN(MAX(0, surface.cursor_x), width - 1) : -1;
    int clamped_y       = surface.cursor_visible ? MIN(MAX(0, surface.cursor_y), height - 1) : -1;
    bool cursor_changed = (full_redraw || surface.cursor_visible != terminal_previous_cursor_visible || (surface.cursor_visible && (clamped_x != terminal_previous_cursor_x || clamped_y != terminal_previous_cursor_y)));

    if (frame_body.count > 0 || cursor_changed) {
        String output = string_new_uninitialized_with_capacity_and_allocator(frame_body.count + 128, temporary_allocator);
        string_append_bytes(&output, "\x1b[?2026h", 8);

        if (frame_body.count > 0) {
            string_append_bytes(&output, "\x1b[?25l", 6);
            string_append(&output, frame_body);
            terminal_append_style_transition(&output, &current_style, &has_current_style, (Theme_Style) { 0 });
        }

        if (surface.cursor_visible) {
            terminal_append_cursor_position(&output, clamped_x, clamped_y);
            if (frame_body.count > 0 || !terminal_previous_cursor_visible || full_redraw) {
                string_append_bytes(&output, "\x1b[?25h", 6);
            }
        } else if (frame_body.count == 0 && terminal_previous_cursor_visible) {
            string_append_bytes(&output, "\x1b[?25l", 6);
        }

        string_append_bytes(&output, "\x1b[?2026l", 8);
        platform_terminal_write(output.data, output.count);
    }

    Terminal_Cell *swapped  = terminal_previous_cells;
    terminal_previous_cells = terminal_current_cells;
    terminal_current_cells  = swapped;

    terminal_previous_width          = width;
    terminal_previous_height         = height;
    terminal_previous_theme          = theme;
    terminal_previous_valid          = true;
    terminal_previous_cursor_x       = clamped_x;
    terminal_previous_cursor_y       = clamped_y;
    terminal_previous_cursor_visible = surface.cursor_visible;
}

const Renderer terminal_renderer = {
    .name                    = "terminal",
    .label                   = "Terminal",
    .supports_smooth_scroll  = false,
    .supports_font_size      = false,
    .uses_graphical_widgets  = false,
    .shows_editor_scrollbars = false,
    .initialize              = terminal_renderer_initialize,
    .shutdown                = terminal_renderer_shutdown,
    .get_viewport_size       = terminal_renderer_get_viewport_size,
    .poll_event              = terminal_input_poll_event,
    .has_pending_events      = terminal_input_has_pending_events,
    .present                 = terminal_renderer_present,
    .set_clipboard           = terminal_renderer_set_clipboard,
    .get_clipboard           = NULL,
};
