#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(EDITOR_SHARED)
#if defined(_WIN32)
#if defined(EDITOR_BUILDING_LIBRARY)
#define EDITOR_API __declspec(dllexport)
#else
#define EDITOR_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define EDITOR_API __attribute__((visibility("default")))
#else
#define EDITOR_API
#endif
#else
#define EDITOR_API
#endif

typedef struct editor_context Editor_Context;

#define EDITOR_KEY_CODE_MASK        0xFFFF
#define EDITOR_KEY_MODIFIER_ALT     (1 << 16)
#define EDITOR_KEY_MODIFIER_CONTROL (1 << 17)
#define EDITOR_KEY_MODIFIER_SHIFT   (1 << 18)
#define EDITOR_KEY_MODIFIER_COMMAND (1 << 19)

typedef enum editor_key {
    EDITOR_KEY_BACKSPACE  = 127,
    EDITOR_KEY_ARROW_UP   = 1000,
    EDITOR_KEY_ARROW_DOWN,
    EDITOR_KEY_ARROW_LEFT,
    EDITOR_KEY_ARROW_RIGHT,
    EDITOR_KEY_HOME,
    EDITOR_KEY_END,
    EDITOR_KEY_DELETE,
    EDITOR_KEY_PAGE_UP,
    EDITOR_KEY_PAGE_DOWN,
    EDITOR_KEY_FUNCTION_1,
    EDITOR_KEY_FUNCTION_2,
    EDITOR_KEY_FUNCTION_3,
    EDITOR_KEY_FUNCTION_4,
    EDITOR_KEY_FUNCTION_5,
    EDITOR_KEY_FUNCTION_6,
    EDITOR_KEY_FUNCTION_7,
    EDITOR_KEY_FUNCTION_8,
    EDITOR_KEY_FUNCTION_9,
    EDITOR_KEY_FUNCTION_10,
    EDITOR_KEY_FUNCTION_11,
    EDITOR_KEY_FUNCTION_12,
} Editor_Key;

typedef enum editor_mouse_event_kind {
    EDITOR_MOUSE_EVENT_NONE = 0,
    EDITOR_MOUSE_EVENT_PRESS,
    EDITOR_MOUSE_EVENT_DRAG,
    EDITOR_MOUSE_EVENT_RELEASE,
    EDITOR_MOUSE_EVENT_WHEEL_UP,
    EDITOR_MOUSE_EVENT_WHEEL_DOWN,
    EDITOR_MOUSE_EVENT_WHEEL_LEFT,
    EDITOR_MOUSE_EVENT_WHEEL_RIGHT,
} Editor_Mouse_Event_Kind;

typedef enum editor_mouse_button {
    EDITOR_MOUSE_BUTTON_NONE = 0,
    EDITOR_MOUSE_BUTTON_LEFT,
    EDITOR_MOUSE_BUTTON_MIDDLE,
    EDITOR_MOUSE_BUTTON_RIGHT,
} Editor_Mouse_Button;

typedef struct editor_mouse_event {
    Editor_Mouse_Event_Kind kind;
    Editor_Mouse_Button button;
    int x;
    int y;
    float precise_x;
    float precise_y;
    float wheel_delta;
    bool has_precise_position;
    bool shift;
    bool alt;
    bool control;
    bool command;
} Editor_Mouse_Event;

typedef enum editor_render_style {
    EDITOR_RENDER_STYLE_NORMAL = 0,
    EDITOR_RENDER_STYLE_DIM,
    EDITOR_RENDER_STYLE_INVERTED,
    EDITOR_RENDER_STYLE_DIM_INVERTED,
    EDITOR_RENDER_STYLE_GUTTER,
    EDITOR_RENDER_STYLE_DIVIDER,
    EDITOR_RENDER_STYLE_SELECTION,
    EDITOR_RENDER_STYLE_MATCHING_BRACKET,
    EDITOR_RENDER_STYLE_SECONDARY_CURSOR,
    EDITOR_RENDER_STYLE_CURRENT_LINE,
    EDITOR_RENDER_STYLE_CURRENT_LINE_GUTTER,
    EDITOR_RENDER_STYLE_INDENT_GUIDE,
    EDITOR_RENDER_STYLE_STATUS_BAR_ACTIVE,
    EDITOR_RENDER_STYLE_STATUS_BAR_INACTIVE,
    EDITOR_RENDER_STYLE_DIALOG_BACKGROUND,
    EDITOR_RENDER_STYLE_DIALOG_BORDER,
    EDITOR_RENDER_STYLE_DIALOG_SELECTED,
    EDITOR_RENDER_STYLE_DIALOG_TITLE,
    EDITOR_RENDER_STYLE_DIALOG_MUTED,
    EDITOR_RENDER_STYLE_DIALOG_SCROLLBAR,
    EDITOR_RENDER_STYLE_DIALOG_SHADOW,
    EDITOR_RENDER_STYLE_SYNTAX_COMMENT,
    EDITOR_RENDER_STYLE_SYNTAX_STRING,
    EDITOR_RENDER_STYLE_SYNTAX_NUMBER,
    EDITOR_RENDER_STYLE_SYNTAX_KEYWORD,
    EDITOR_RENDER_STYLE_SYNTAX_TYPE,
    EDITOR_RENDER_STYLE_SYNTAX_PREPROCESSOR,
    EDITOR_RENDER_STYLE_GIT_ADDED,
    EDITOR_RENDER_STYLE_GIT_MODIFIED,
    EDITOR_RENDER_STYLE_GIT_DELETED,
    EDITOR_RENDER_STYLE_COUNT,
} Editor_Render_Style;

typedef struct editor_rgb_color {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} Editor_Rgb_Color;

typedef struct editor_resolved_style {
    Editor_Rgb_Color foreground;
    Editor_Rgb_Color background;
    bool bold;
    bool dim;
} Editor_Resolved_Style;

typedef enum editor_draw_command_kind {
    EDITOR_DRAW_COMMAND_CLEAR = 0,
    EDITOR_DRAW_COMMAND_RECTANGLE,
    EDITOR_DRAW_COMMAND_BOX_BORDER,
    EDITOR_DRAW_COMMAND_HORIZONTAL_LINE,
    EDITOR_DRAW_COMMAND_VERTICAL_LINE,
    EDITOR_DRAW_COMMAND_TEXT,
    EDITOR_DRAW_COMMAND_DIM_BACKDROP,
    EDITOR_DRAW_COMMAND_SHADOW,
    EDITOR_DRAW_COMMAND_HIGHLIGHT_LINE,
    EDITOR_DRAW_COMMAND_SET_CLIP,
    EDITOR_DRAW_COMMAND_CLEAR_CLIP,
    EDITOR_DRAW_COMMAND_SET_CURSOR,
    EDITOR_DRAW_COMMAND_BEGIN_SCROLL_REGION,
    EDITOR_DRAW_COMMAND_END_SCROLL_REGION,
    EDITOR_DRAW_COMMAND_SCROLLBAR,
    EDITOR_DRAW_COMMAND_DIALOG_PANEL,
    EDITOR_DRAW_COMMAND_DIALOG_SEPARATOR,
    EDITOR_DRAW_COMMAND_DIALOG_INPUT_FIELD,
    EDITOR_DRAW_COMMAND_DIALOG_SELECTED_ROW,
    EDITOR_DRAW_COMMAND_DIALOG_BUTTON,
    EDITOR_DRAW_COMMAND_DIALOG_SETTING_VALUE,
    EDITOR_DRAW_COMMAND_STATUS_BAR,
    EDITOR_DRAW_COMMAND_SPLIT_DIVIDER,
} Editor_Draw_Command_Kind;

typedef struct editor_draw_command {
    const char *text;
    int text_length;
    const char *secondary_text;
    int secondary_text_length;
    int x;
    int y;
    int width;
    int height;
    int gutter_width;
    float offset_y;
    float thumb_height;
    uint8_t kind;
    uint8_t style;
    uint8_t background_style;
    uint8_t status_external_state;
    bool has_background_style;
    bool cursor_visible;
    bool active;
    bool dim_backdrop;
    bool has_footer;
    bool compact_vertical;
    bool setting_is_boolean;
    bool setting_boolean_value;
    bool status_dirty;
} Editor_Draw_Command;

typedef struct editor_frame {
    int viewport_width;
    int viewport_height;
    const Editor_Draw_Command *commands;
    int command_count;
} Editor_Frame;

typedef struct editor_cursor_position {
    int line;
    int column;
    int byte_index;
} Editor_Cursor_Position;

typedef void (*Editor_Wakeup_Callback)(void *user_data);
typedef bool (*Editor_Set_Clipboard_Callback)(const char *text, size_t length, void *user_data);
typedef bool (*Editor_Get_Clipboard_Callback)(char **output_text, size_t *output_length, void *user_data);
typedef void (*Editor_Free_Clipboard_Callback)(char *text, void *user_data);

typedef struct editor_config {
    int viewport_width;
    int viewport_height;
    const char *workspace_directory;
    bool load_user_settings;
    bool enable_sessions;
    bool enable_git;
    bool enable_file_watcher;
    bool supports_smooth_scroll;
    bool uses_graphical_widgets;
    bool shows_editor_scrollbars;
    Editor_Wakeup_Callback on_wakeup;
    Editor_Set_Clipboard_Callback on_set_clipboard;
    Editor_Get_Clipboard_Callback on_get_clipboard;
    Editor_Free_Clipboard_Callback on_free_clipboard;
    void *user_data;
} Editor_Config;

EDITOR_API const char *editor_version(void);
EDITOR_API Editor_Config editor_default_config(void);
EDITOR_API Editor_Context *editor_create(const Editor_Config *config);
EDITOR_API void editor_destroy(Editor_Context *context);
EDITOR_API const char *editor_get_last_error(const Editor_Context *context);

EDITOR_API void editor_resize(Editor_Context *context, int width, int height);
EDITOR_API bool editor_push_key(Editor_Context *context, int key);
EDITOR_API bool editor_push_text(Editor_Context *context, const char *utf8_text, size_t length);
EDITOR_API bool editor_push_mouse(Editor_Context *context, const Editor_Mouse_Event *event);
EDITOR_API bool editor_push_paste(Editor_Context *context, const char *utf8_text, size_t length);
EDITOR_API bool editor_execute_action(Editor_Context *context, const char *action_name);
EDITOR_API bool editor_poll_updates(Editor_Context *context);
EDITOR_API bool editor_needs_animation_frame(Editor_Context *context);
EDITOR_API bool editor_wants_quit(const Editor_Context *context);
EDITOR_API void editor_clear_quit(Editor_Context *context);
EDITOR_API int editor_get_wakeup_descriptor(const Editor_Context *context);
EDITOR_API Editor_Frame editor_build_frame(Editor_Context *context);
EDITOR_API Editor_Resolved_Style editor_resolve_style_rgb(const Editor_Context *context, uint8_t style, bool has_background_style, uint8_t background_style, bool line_highlighted);

EDITOR_API int editor_new_buffer(Editor_Context *context);
EDITOR_API int editor_open_file(Editor_Context *context, const char *path);
EDITOR_API int editor_open_memory(Editor_Context *context, const char *name, const char *utf8_text, size_t length);
EDITOR_API bool editor_set_buffer_text(Editor_Context *context, int buffer_index, const char *utf8_text, size_t length);
EDITOR_API bool editor_copy_buffer_text(Editor_Context *context, int buffer_index, char **output_text, size_t *output_length);
EDITOR_API void editor_free_string(char *text);
EDITOR_API bool editor_save_buffer(Editor_Context *context, int buffer_index);
EDITOR_API bool editor_close_buffer(Editor_Context *context, int buffer_index);
EDITOR_API int editor_get_buffer_count(const Editor_Context *context);
EDITOR_API int editor_get_current_buffer_index(const Editor_Context *context);
EDITOR_API bool editor_set_current_buffer_index(Editor_Context *context, int buffer_index);
EDITOR_API const char *editor_get_buffer_name(Editor_Context *context, int buffer_index);
EDITOR_API bool editor_is_buffer_dirty(const Editor_Context *context, int buffer_index);
EDITOR_API int editor_get_buffer_line_count(const Editor_Context *context, int buffer_index);
EDITOR_API bool editor_set_buffer_syntax(Editor_Context *context, int buffer_index, const char *syntax_name);
EDITOR_API bool editor_get_cursor(Editor_Context *context, Editor_Cursor_Position *output_position);
EDITOR_API bool editor_set_cursor(Editor_Context *context, int line, int column);

EDITOR_API bool editor_set_workspace_directory(Editor_Context *context, const char *path);
EDITOR_API bool editor_set_theme(Editor_Context *context, const char *theme_name);
EDITOR_API bool editor_set_setting(Editor_Context *context, const char *key, const char *value);
EDITOR_API bool editor_set_keybinding(Editor_Context *context, const char *action_name, const char *shortcut, bool add_mode);

#ifdef __cplusplus
}
#endif

#endif
