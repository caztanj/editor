#define SETTING_FONT_SIZE_DEFAULT 18
#define SETTING_FONT_SIZE_MINIMUM 10
#define SETTING_FONT_SIZE_MAXIMUM 40

typedef enum {
    TRIM_TRAILING_WHITESPACE_EXCEPT_CURSOR_LINE = 0,
    TRIM_TRAILING_WHITESPACE_ALL_LINES,
    TRIM_TRAILING_WHITESPACE_OFF,
} Trim_Trailing_Whitespace_Mode;

typedef struct settings {
    int tab_width;
    int font_size;
    int trim_trailing_whitespace_on_save;
    int theme_index;
    bool line_numbers;
    bool line_wrap;
    bool syntax_highlighting;
    bool highlight_current_line;
    bool highlight_matching_brackets;
    bool git_indicators;
    bool indent_guides;
    bool insert_spaces;
    bool detect_indentation;
} Settings;

typedef enum {
    SETTING_BOOLEAN,
    SETTING_INTEGER,
    SETTING_CHOICE,
    SETTING_THEME,
    SETTING_RENDERER,
    SETTING_ACTION,
} Setting_Type;

typedef struct setting_choice {
    const char *name;
    const char *label;
} Setting_Choice;

typedef struct setting_descriptor {
    const char *key;
    const char *label;
    Setting_Type type;
    size_t value_offset;
    bool has_value;
    bool default_boolean;
    int default_integer;
    int minimum_integer;
    int maximum_integer;
    const Setting_Choice *choices;
    int choice_count;
    bool requires_font_size_support;
} Setting_Descriptor;

const Setting_Choice trim_trailing_whitespace_choices[] = {
    { "except_cursor_line", "Except cursor line" },
    { "all_lines",          "All lines"          },
    { "off",                "Off"                },
};

struct settings_state {
    Settings settings;
    bool had_keybindings_section;
};

#define settings                        (active_editor_context->settings_state->settings)
#define settings_had_keybindings_section (active_editor_context->settings_state->had_keybindings_section)

static inline void *get_setting_value_pointer(const Setting_Descriptor *descriptor) {
    if (!descriptor || !descriptor->has_value) return NULL;
    return (u8 *)&settings + descriptor->value_offset;
}

const Setting_Descriptor setting_descriptors[] = {
    { "line_numbers",                     "Line numbers",                     SETTING_BOOLEAN, offsetof(Settings, line_numbers),                     true,  false, 0,                                           0,                         0,                         NULL,                             0, false },
    { "line_wrap",                        "Line wrap",                        SETTING_BOOLEAN, offsetof(Settings, line_wrap),                        true,  false, 0,                                           0,                         0,                         NULL,                             0, false },
    { "syntax_highlighting",              "Syntax highlighting",              SETTING_BOOLEAN, offsetof(Settings, syntax_highlighting),              true,  true,  0,                                           0,                         0,                         NULL,                             0, false },
    { "highlight_current_line",           "Highlight current line",           SETTING_BOOLEAN, offsetof(Settings, highlight_current_line),           true,  true,  0,                                           0,                         0,                         NULL,                             0, false },
    { "highlight_matching_brackets",      "Highlight matching brackets",      SETTING_BOOLEAN, offsetof(Settings, highlight_matching_brackets),      true,  true,  0,                                           0,                         0,                         NULL,                             0, false },
    { "git_indicators",                   "Git indicators",                   SETTING_BOOLEAN, offsetof(Settings, git_indicators),                   true,  true,  0,                                           0,                         0,                         NULL,                             0, false },
    { "indent_guides",                    "Indent guides",                    SETTING_BOOLEAN, offsetof(Settings, indent_guides),                    true,  true,  0,                                           0,                         0,                         NULL,                             0, false },
    { "insert_spaces",                    "Insert spaces",                    SETTING_BOOLEAN, offsetof(Settings, insert_spaces),                    true,  false, 0,                                           0,                         0,                         NULL,                             0, false },
    { "tab_width",                        "Tab width",                        SETTING_INTEGER, offsetof(Settings, tab_width),                        true,  false, 4,                                           1,                         16,                        NULL,                             0, false },
    { "font_size",                        "Font size",                        SETTING_INTEGER, offsetof(Settings, font_size),                        true,  false, SETTING_FONT_SIZE_DEFAULT,                   SETTING_FONT_SIZE_MINIMUM, SETTING_FONT_SIZE_MAXIMUM, NULL,                             0, true  },
    { "detect_indentation",               "Detect indentation",               SETTING_BOOLEAN, offsetof(Settings, detect_indentation),               true,  true,  0,                                           0,                         0,                         NULL,                             0, false },
    { "trim_trailing_whitespace_on_save", "Trim trailing whitespace on save", SETTING_CHOICE,  offsetof(Settings, trim_trailing_whitespace_on_save), true,  false, TRIM_TRAILING_WHITESPACE_EXCEPT_CURSOR_LINE, 0,                         0,                         trim_trailing_whitespace_choices, 3, false },
    { "theme",                            "Theme",                            SETTING_THEME,   offsetof(Settings, theme_index),                      true,  false, 0,                                           0,                         0,                         NULL,                             0, false },
    { "renderer",                         "Renderer",                         SETTING_RENDERER, 0,                                                 false, false, 0,                                           0,                         0,                         NULL,                             0, false },
    { "keybindings",                      "Keybindings",                      SETTING_ACTION,  0,                                                  false, false, 0,                                           0,                         0,                         NULL,                             0, false },
};

const int setting_descriptor_count = (int)(sizeof(setting_descriptors) / sizeof(setting_descriptors[0]));

int get_renderer_count(void);
int get_active_renderer_index(void);
const char *get_renderer_label(int index);
void request_renderer_switch(int target_index);
bool active_renderer_supports_font_size(void);
void append_keybindings_to_settings_content(String *content);
void reset_keybindings_to_defaults_for_settings_load(void);
void parse_keybindings_settings_line(String line);
void open_keybindings_dialog(void);

const Theme *get_active_theme(void) {
    int index = MIN(MAX(0, settings.theme_index), theme_count - 1);
    return themes[index];
}

int get_tab_width(void) {
    return MAX(1, settings.tab_width);
}

int get_configured_font_size(void) {
    return MIN(MAX(SETTING_FONT_SIZE_MINIMUM, settings.font_size), SETTING_FONT_SIZE_MAXIMUM);
}

bool is_setting_visible(const Setting_Descriptor *descriptor) {
    if (descriptor->requires_font_size_support && !active_renderer_supports_font_size()) {
        return false;
    }

    if (descriptor->type == SETTING_RENDERER && (active_editor_context->detached_mode || get_renderer_count() <= 1)) {
        return false;
    }

    return true;
}

int get_visible_setting_count(void) {
    int count = 0;

    for (int i = 0; i < setting_descriptor_count; i++) {
        if (is_setting_visible(&setting_descriptors[i])) {
            count += 1;
        }
    }

    return count;
}

int get_visible_setting_descriptor_index(int visible_index) {
    if (visible_index < 0) return -1;

    int current_visible_index = 0;

    for (int i = 0; i < setting_descriptor_count; i++) {
        if (!is_setting_visible(&setting_descriptors[i])) continue;

        if (current_visible_index == visible_index) {
            return i;
        }

        current_visible_index += 1;
    }

    return -1;
}

int find_visible_setting_index_for_descriptor(int descriptor_index) {
    if (descriptor_index < 0 || descriptor_index >= setting_descriptor_count) return -1;
    if (!is_setting_visible(&setting_descriptors[descriptor_index])) return -1;

    int visible_index = 0;

    for (int i = 0; i < descriptor_index; i++) {
        if (is_setting_visible(&setting_descriptors[i])) {
            visible_index += 1;
        }
    }

    return visible_index;
}

void format_setting_value(const Setting_Descriptor *descriptor, char *output, int output_capacity, bool decorated) {
    if (output_capacity <= 0) return;

    void *value_pointer = get_setting_value_pointer(descriptor);

    if (descriptor->type == SETTING_BOOLEAN) {
        bool value = *(bool *)value_pointer;
        if (decorated) {
            snprintf(output, (size_t)output_capacity, "%s", value ? "[ true ]" : "[ false ]");
        } else {
            snprintf(output, (size_t)output_capacity, "%s", value ? "true" : "false");
        }
        return;
    }

    if (descriptor->type == SETTING_INTEGER) {
        int value = *(int *)value_pointer;

        if (decorated) {
            snprintf(output, (size_t)output_capacity, "[ < %d > ]", value);
        } else {
            snprintf(output, (size_t)output_capacity, "%d", value);
        }

        return;
    }

    if (descriptor->type == SETTING_CHOICE && descriptor->choice_count > 0) {
        int value         = MIN(MAX(0, *(int *)value_pointer), descriptor->choice_count - 1);
        const char *label = descriptor->choices[value].label;

        if (decorated) {
            snprintf(output, (size_t)output_capacity, "[ < %s > ]", label);
        } else {
            snprintf(output, (size_t)output_capacity, "%s", label);
        }

        return;
    }

    if (descriptor->type == SETTING_THEME) {
        int value         = MIN(MAX(0, *(int *)value_pointer), theme_count - 1);
        const char *label = themes[value]->label;

        if (decorated) {
            snprintf(output, (size_t)output_capacity, "[ < %s > ]", label);
        } else {
            snprintf(output, (size_t)output_capacity, "%s", label);
        }

        return;
    }

    if (descriptor->type == SETTING_RENDERER) {
        const char *label = get_renderer_label(get_active_renderer_index());

        if (decorated) {
            snprintf(output, (size_t)output_capacity, "[ < %s > ]", label);
        } else {
            snprintf(output, (size_t)output_capacity, "%s", label);
        }

        return;
    }

    if (descriptor->type == SETTING_ACTION) {
        snprintf(output, (size_t)output_capacity, "%s", decorated ? "[ Open ]" : "Open");
    }
}

bool is_ascii_space(char character) {
    return character == ' ' || character == '\t' || character == '\r' || character == '\n';
}

char ascii_to_lower(char character) {
    if (character >= 'A' && character <= 'Z') {
        return (char)(character - 'A' + 'a');
    }

    return character;
}

String trim_string(String string) {
    int start = 0;

    while (start < string.count && is_ascii_space((char)string.data[start])) {
        start += 1;
    }

    int end = string.count;

    while (end > start && is_ascii_space((char)string.data[end - 1])) {
        end -= 1;
    }

    return slice(string, start, end - start);
}

bool string_equals_cstring(String string, const char *cstring) {
    int length = (int)strlen(cstring);

    if (string.count != length) return false;
    if (length == 0)            return true;

    return memcmp(string.data, cstring, (size_t)length) == 0;
}

char *get_settings_directory_with_allocator(Allocator allocator) {
    return platform_get_config_directory(allocator);
}

char *get_settings_path_with_allocator(Allocator allocator) {
    char *directory = get_settings_directory_with_allocator(temporary_allocator);

    if (!directory) return NULL;

    int directory_length = (int)strlen(directory);
    char *path           = memory_allocate_uninitialized(allocator, (s64)directory_length + 10);

    snprintf(path, (size_t)directory_length + 10, "%s/settings", directory);

    return path;
}

bool ensure_directory_exists(const char *path) {
    if (!path || path[0] == '\0') return false;

    int length   = (int)strlen(path);
    char *buffer = memory_allocate_uninitialized(temporary_allocator, (s64)length + 1);

    memcpy(buffer, path, (size_t)length + 1);

    for (int i = 1; i < length; i++) {
        if (!platform_is_path_separator((u8)buffer[i])) continue;
        if (i == 2 && buffer[1] == ':')                 continue;

        char separator = buffer[i];
        buffer[i]      = '\0';

        if (!platform_create_directory(buffer)) return false;

        buffer[i]      = separator;
    }

    return platform_create_directory(buffer);
}

bool save_settings_to_path(const char *path) {
    if (!path) return false;

    String content = string_new_with_capacity_and_allocator(512, temporary_allocator);
    char line_buffer[256];

    for (int i = 0; i < setting_descriptor_count; i++) {
        const Setting_Descriptor *descriptor = &setting_descriptors[i];
        void *value_pointer                  = get_setting_value_pointer(descriptor);
        int formatted_length                 = 0;

        if (descriptor->type == SETTING_BOOLEAN) {
            bool value       = *(bool *)value_pointer;
            formatted_length = snprintf(line_buffer, sizeof(line_buffer), "%s = %s\n", descriptor->key, value ? "true" : "false");
        } else if (descriptor->type == SETTING_INTEGER) {
            int value        = *(int *)value_pointer;
            formatted_length = snprintf(line_buffer, sizeof(line_buffer), "%s = %d\n", descriptor->key, value);
        } else if (descriptor->type == SETTING_CHOICE && descriptor->choice_count > 0) {
            int value        = MIN(MAX(0, *(int *)value_pointer), descriptor->choice_count - 1);
            formatted_length = snprintf(line_buffer, sizeof(line_buffer), "%s = %s\n", descriptor->key, descriptor->choices[value].name);
        } else if (descriptor->type == SETTING_THEME) {
            int value        = MIN(MAX(0, *(int *)value_pointer), theme_count - 1);
            formatted_length = snprintf(line_buffer, sizeof(line_buffer), "%s = %s\n", descriptor->key, themes[value]->name);
        } else if (descriptor->type == SETTING_ACTION) {
            continue;
        }

        if (formatted_length > 0) {
            int clamped_length = MIN(formatted_length, (int)sizeof(line_buffer) - 1);
            string_append_bytes(&content, line_buffer, clamped_length);
        }
    }

    append_keybindings_to_settings_content(&content);

    return platform_write_file_atomically(path, content.data, (s64)content.count, false, NULL);
}

bool save_settings(void) {
    if (!active_editor_context->enable_user_settings) return false;

    char *directory = get_settings_directory_with_allocator(temporary_allocator);

    if (!ensure_directory_exists(directory)) return false;

    char *path = get_settings_path_with_allocator(temporary_allocator);

    return save_settings_to_path(path);
}

void apply_default_settings(void) {
    for (int i = 0; i < setting_descriptor_count; i++) {
        const Setting_Descriptor *descriptor = &setting_descriptors[i];
        void *value_pointer                  = get_setting_value_pointer(descriptor);

        if (descriptor->type == SETTING_BOOLEAN) {
            *(bool *)value_pointer = descriptor->default_boolean;
        } else if (descriptor->type == SETTING_INTEGER) {
            *(int *)value_pointer = descriptor->default_integer;
        } else if (descriptor->type == SETTING_CHOICE) {
            *(int *)value_pointer = descriptor->default_integer;
        } else if (descriptor->type == SETTING_THEME) {
            *(int *)value_pointer = 0;
        }
    }
}

bool parse_strict_unsigned_integer(String text, int maximum_clamp, int *output_value) {
    if (text.count <= 0) return false;

    int parsed = 0;

    for (int i = 0; i < text.count; i++) {
        u8 byte = text.data[i];

        if (byte < '0' || byte > '9') return false;

        if (parsed <= maximum_clamp) {
            parsed = parsed * 10 + (int)(byte - '0');
        }
    }

    *output_value = parsed;

    return true;
}

int find_setting_choice_index_by_name(const Setting_Descriptor *descriptor, String name) {
    for (int choice_index = 0; choice_index < descriptor->choice_count; choice_index++) {
        const char *choice_name = descriptor->choices[choice_index].name;
        int length              = (int)strlen(choice_name);

        if (name.count != length) continue;

        bool matched = true;

        for (int i = 0; i < length; i++) {
            if (ascii_to_lower((char)name.data[i]) != ascii_to_lower(choice_name[i])) {
                matched = false;
                break;
            }
        }

        if (matched) return choice_index;
    }

    return -1;
}

void load_settings_from_path(const char *path) {
    apply_default_settings();
    reset_keybindings_to_defaults_for_settings_load();
    settings_had_keybindings_section = false;

    if (!path) return;

    String content = { 0 };

    if (!platform_read_entire_file(path, temporary_allocator, &content) || content.count <= 0) {
        return;
    }

    int position               = 0;
    bool in_keybindings_section = false;

    while (position < content.count) {
        int line_start = position;

        while (position < content.count && content.data[position] != '\n') {
            position += 1;
        }

        String raw_line = slice(content, line_start, position - line_start);

        if (position < content.count && content.data[position] == '\n') {
            position += 1;
        }

        String line = trim_string(raw_line);

        if (line.count == 0 || line.data[0] == '#') continue;

        if (string_equals_cstring(line, "[keybindings]")) {
            in_keybindings_section           = true;
            settings_had_keybindings_section = true;
            continue;
        }

        if (line.data[0] == '[') {
            in_keybindings_section = false;
            continue;
        }

        if (in_keybindings_section) {
            parse_keybindings_settings_line(line);
            continue;
        }

        Split_From_Left_Result pair = split_from_left(line, '=');

        if (!pair.found) continue;

        String key   = trim_string(pair.left);
        String value = trim_string(pair.right);

        for (int i = 0; i < setting_descriptor_count; i++) {
            const Setting_Descriptor *descriptor = &setting_descriptors[i];

            if (!string_equals_cstring(key, descriptor->key)) continue;

            void *value_pointer = get_setting_value_pointer(descriptor);

            if (descriptor->type == SETTING_BOOLEAN) {
                if (string_equals_cstring(value, "true")) {
                    *(bool *)value_pointer = true;
                } else if (string_equals_cstring(value, "false")) {
                    *(bool *)value_pointer = false;
                }
            } else if (descriptor->type == SETTING_INTEGER) {
                int parsed_value = 0;

                if (parse_strict_unsigned_integer(value, descriptor->maximum_integer, &parsed_value)) {
                    *(int *)value_pointer = MIN(MAX(parsed_value, descriptor->minimum_integer), descriptor->maximum_integer);
                }
            } else if (descriptor->type == SETTING_CHOICE) {
                int parsed_index = find_setting_choice_index_by_name(descriptor, value);

                if (parsed_index >= 0) {
                    *(int *)value_pointer = parsed_index;
                }
            } else if (descriptor->type == SETTING_THEME) {
                int parsed_index = find_theme_index_by_name(value);

                if (parsed_index >= 0) {
                    *(int *)value_pointer = parsed_index;
                }
            }

            break;
        }
    }
}

void load_settings(void) {
    if (!active_editor_context->enable_user_settings) {
        apply_default_settings();
        reset_keybindings_to_defaults_for_settings_load();
        settings_had_keybindings_section = false;
        return;
    }

    char *path = get_settings_path_with_allocator(temporary_allocator);
    load_settings_from_path(path);
}

void handle_git_indicators_setting_changed(void);

void adjust_setting(int index, int delta) {
    assert(index >= 0 && index < setting_descriptor_count);

    if (delta == 0) return;

    const Setting_Descriptor *descriptor = &setting_descriptors[index];
    void *value_pointer                  = get_setting_value_pointer(descriptor);
    bool changed                         = false;

    if (descriptor->type == SETTING_BOOLEAN) {
        bool *value     = (bool *)value_pointer;
        bool next_value = !(*value);
        changed         = (next_value != *value);
        *value          = next_value;
    } else if (descriptor->type == SETTING_INTEGER) {
        int *value     = (int *)value_pointer;
        int next_value = MIN(MAX(*value + delta, descriptor->minimum_integer), descriptor->maximum_integer);
        changed        = (next_value != *value);
        *value         = next_value;
    } else if (descriptor->type == SETTING_CHOICE && descriptor->choice_count > 0) {
        int *value     = (int *)value_pointer;
        int next_value = (*value + delta) % descriptor->choice_count;

        if (next_value < 0) next_value += descriptor->choice_count;

        changed = (next_value != *value);
        *value  = next_value;
    } else if (descriptor->type == SETTING_THEME && theme_count > 0) {
        int *value     = (int *)value_pointer;
        int next_value = (*value + delta) % theme_count;

        if (next_value < 0) next_value += theme_count;

        changed = (next_value != *value);
        *value  = next_value;
    } else if (descriptor->type == SETTING_RENDERER) {
        if (active_editor_context->detached_mode) return;

        int count = get_renderer_count();

        if (count > 1) {
            int next_index = (get_active_renderer_index() + delta) % count;

            if (next_index < 0) next_index += count;

            request_renderer_switch(next_index);
        }

        return;
    } else if (descriptor->type == SETTING_ACTION) {
        return;
    }

    if (changed) {
        save_settings();

        if (value_pointer == &settings.git_indicators) {
            handle_git_indicators_setting_changed();
        }
    }
}

void toggle_setting(int index) {
    assert(index >= 0 && index < setting_descriptor_count);

    const Setting_Descriptor *descriptor = &setting_descriptors[index];
    void *value_pointer                  = get_setting_value_pointer(descriptor);
    bool changed                         = false;

    if (descriptor->type == SETTING_BOOLEAN) {
        bool *value     = (bool *)value_pointer;
        bool next_value = !(*value);
        changed         = (next_value != *value);
        *value          = next_value;
    } else if (descriptor->type == SETTING_INTEGER) {
        int *value     = (int *)value_pointer;
        int next_value = (*value < descriptor->maximum_integer) ? (*value + 1) : descriptor->minimum_integer;
        changed        = (next_value != *value);
        *value         = next_value;
    } else if (descriptor->type == SETTING_CHOICE && descriptor->choice_count > 0) {
        int *value     = (int *)value_pointer;
        int next_value = (*value + 1) % descriptor->choice_count;
        changed        = (next_value != *value);
        *value         = next_value;
    } else if (descriptor->type == SETTING_THEME && theme_count > 0) {
        int *value     = (int *)value_pointer;
        int next_value = (*value + 1) % theme_count;
        changed        = (next_value != *value);
        *value         = next_value;
    } else if (descriptor->type == SETTING_RENDERER) {
        if (active_editor_context->detached_mode) return;

        int count = get_renderer_count();

        if (count > 1) {
            int next_index = (get_active_renderer_index() + 1) % count;

            request_renderer_switch(next_index);
        }

        return;
    } else if (descriptor->type == SETTING_ACTION) {
        open_keybindings_dialog();
        return;
    }

    if (changed) {
        save_settings();

        if (value_pointer == &settings.git_indicators) {
            handle_git_indicators_setting_changed();
        }
    }
}

void toggle_setting_by_key(const char *key) {
    for (int i = 0; i < setting_descriptor_count; i++) {
        if (strcmp(setting_descriptors[i].key, key) == 0) {
            toggle_setting(i);
            return;
        }
    }
}
