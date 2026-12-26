#define KEY_CODE_MASK        0xFFFF
#define KEY_MODIFIER_ALT     (1 << 16)
#define KEY_MODIFIER_CONTROL (1 << 17)
#define KEY_MODIFIER_SHIFT   (1 << 18)
#define KEY_MODIFIER_COMMAND (1 << 19)

#define CONTROL_KEY(key)        (KEY_MODIFIER_CONTROL | (int)(u8)(key))
#define ALT_KEY(key)            (KEY_MODIFIER_ALT | (int)(u8)(key))
#define ALT_SHIFT_KEY(key)      (KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | (int)(u8)(key))
#define CONTROL_SHIFT_KEY(key)  (KEY_MODIFIER_CONTROL | KEY_MODIFIER_SHIFT | (int)(u8)(key))
#define COMMAND_KEY(key)        (KEY_MODIFIER_COMMAND | (int)(u8)(key))
#define COMMAND_SHIFT_KEY(key)  (KEY_MODIFIER_COMMAND | KEY_MODIFIER_SHIFT | (int)(u8)(key))

enum Key {
    BACKSPACE = 127,
    ARROW_UP  = 1000,
    ARROW_DOWN,
    ARROW_LEFT,
    ARROW_RIGHT,
    HOME,
    END,
    DELETE,
    PAGE_UP,
    PAGE_DOWN,
    FUNCTION_KEY_1,
    FUNCTION_KEY_2,
    FUNCTION_KEY_3,
    FUNCTION_KEY_4,
    FUNCTION_KEY_5,
    FUNCTION_KEY_6,
    FUNCTION_KEY_7,
    FUNCTION_KEY_8,
    FUNCTION_KEY_9,
    FUNCTION_KEY_10,
    FUNCTION_KEY_11,
    FUNCTION_KEY_12,

    SHIFT_ARROW_UP            = KEY_MODIFIER_SHIFT | ARROW_UP,
    SHIFT_ARROW_DOWN          = KEY_MODIFIER_SHIFT | ARROW_DOWN,
    SHIFT_ARROW_LEFT          = KEY_MODIFIER_SHIFT | ARROW_LEFT,
    SHIFT_ARROW_RIGHT         = KEY_MODIFIER_SHIFT | ARROW_RIGHT,
    ALT_ARROW_UP              = KEY_MODIFIER_ALT | ARROW_UP,
    ALT_ARROW_DOWN            = KEY_MODIFIER_ALT | ARROW_DOWN,
    ALT_ARROW_LEFT            = KEY_MODIFIER_ALT | ARROW_LEFT,
    ALT_ARROW_RIGHT           = KEY_MODIFIER_ALT | ARROW_RIGHT,
    ALT_SHIFT_ARROW_UP        = KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | ARROW_UP,
    ALT_SHIFT_ARROW_DOWN      = KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | ARROW_DOWN,
    ALT_SHIFT_ARROW_LEFT      = KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | ARROW_LEFT,
    ALT_SHIFT_ARROW_RIGHT     = KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | ARROW_RIGHT,
    SHIFT_HOME                = KEY_MODIFIER_SHIFT | HOME,
    SHIFT_END                 = KEY_MODIFIER_SHIFT | END,
    CONTROL_HOME              = KEY_MODIFIER_CONTROL | HOME,
    CONTROL_END               = KEY_MODIFIER_CONTROL | END,
    CONTROL_SHIFT_HOME        = KEY_MODIFIER_CONTROL | KEY_MODIFIER_SHIFT | HOME,
    CONTROL_SHIFT_END         = KEY_MODIFIER_CONTROL | KEY_MODIFIER_SHIFT | END,
    COMMAND_ARROW_UP          = KEY_MODIFIER_COMMAND | ARROW_UP,
    COMMAND_ARROW_DOWN        = KEY_MODIFIER_COMMAND | ARROW_DOWN,
    COMMAND_ARROW_LEFT        = KEY_MODIFIER_COMMAND | ARROW_LEFT,
    COMMAND_ARROW_RIGHT       = KEY_MODIFIER_COMMAND | ARROW_RIGHT,
    COMMAND_SHIFT_ARROW_UP    = KEY_MODIFIER_COMMAND | KEY_MODIFIER_SHIFT | ARROW_UP,
    COMMAND_SHIFT_ARROW_DOWN  = KEY_MODIFIER_COMMAND | KEY_MODIFIER_SHIFT | ARROW_DOWN,
    COMMAND_SHIFT_ARROW_LEFT  = KEY_MODIFIER_COMMAND | KEY_MODIFIER_SHIFT | ARROW_LEFT,
    COMMAND_SHIFT_ARROW_RIGHT = KEY_MODIFIER_COMMAND | KEY_MODIFIER_SHIFT | ARROW_RIGHT,
    SHIFT_PAGE_UP             = KEY_MODIFIER_SHIFT | PAGE_UP,
    SHIFT_PAGE_DOWN           = KEY_MODIFIER_SHIFT | PAGE_DOWN,
    SHIFT_TAB                 = KEY_MODIFIER_SHIFT | '\t',
    SHIFT_ENTER               = KEY_MODIFIER_SHIFT | '\r',
    CONTROL_ENTER             = KEY_MODIFIER_CONTROL | '\r',
    ALT_ENTER                 = KEY_MODIFIER_ALT | '\r',
    COMMAND_ENTER             = KEY_MODIFIER_COMMAND | '\r',
    ALT_BACKSPACE             = KEY_MODIFIER_ALT | BACKSPACE,
    ALT_DELETE                = KEY_MODIFIER_ALT | DELETE,
    CONTROL_DELETE            = KEY_MODIFIER_CONTROL | DELETE,
};

typedef enum {
    MOUSE_EVENT_NONE,
    MOUSE_EVENT_PRESS,
    MOUSE_EVENT_DRAG,
    MOUSE_EVENT_RELEASE,
    MOUSE_EVENT_WHEEL_UP,
    MOUSE_EVENT_WHEEL_DOWN,
    MOUSE_EVENT_WHEEL_LEFT,
    MOUSE_EVENT_WHEEL_RIGHT,
} Mouse_Event_Kind;

typedef enum {
    MOUSE_BUTTON_NONE,
    MOUSE_BUTTON_LEFT,
    MOUSE_BUTTON_MIDDLE,
    MOUSE_BUTTON_RIGHT,
} Mouse_Button;

typedef struct mouse_event {
    Mouse_Event_Kind kind;
    Mouse_Button button;
    int x;
    int y;
    float32 precise_x;
    float32 precise_y;
    float32 wheel_delta;
    bool has_precise_position;
    bool shift;
    bool alt;
    bool control;
    bool command;
} Mouse_Event;

typedef enum {
    INPUT_EVENT_NONE,
    INPUT_EVENT_KEY,
    INPUT_EVENT_TEXT,
    INPUT_EVENT_MOUSE,
    INPUT_EVENT_PASTE,
    INPUT_EVENT_RESIZE,
    INPUT_EVENT_WAKEUP,
    INPUT_EVENT_HOVER,
    INPUT_EVENT_CLOSE_REQUEST,
    INPUT_EVENT_EOF,
} Input_Event_Kind;

typedef struct input_event {
    Input_Event_Kind kind;
    int key;
    u8 utf8_bytes[32];
    int utf8_length;
    Mouse_Event mouse;
    String pasted_text;
    int viewport_width;
    int viewport_height;
} Input_Event;

typedef enum {
    ACTION_NONE = -1,
    ACTION_NEW_BUFFER = 0,
    ACTION_SAVE,
    ACTION_SAVE_AS,
    ACTION_SAVE_ALL,
    ACTION_RELOAD_BUFFER,
    ACTION_CLOSE_BUFFER,
    ACTION_BUFFER_LIST,
    ACTION_BUFFER_INFO,
    ACTION_SPLIT_VIEW,
    ACTION_SWITCH_VIEW,
    ACTION_FIND,
    ACTION_FIND_LIST,
    ACTION_FIND_IN_BUFFERS,
    ACTION_FIND_IN_FOLDER,
    ACTION_GOTO_LINE,
    ACTION_JUMP_TO_MATCHING_BRACKET,
    ACTION_NEXT_GIT_CHANGE,
    ACTION_PREVIOUS_GIT_CHANGE,
    ACTION_OPEN_FILE_EXPLORER,
    ACTION_OPEN_FOLDER,
    ACTION_OPEN_SETTINGS,
    ACTION_OPEN_KEYBINDINGS,
    ACTION_RESET_ALL_KEYBINDINGS,
    ACTION_TOGGLE_LINE_NUMBERS,
    ACTION_TOGGLE_LINE_WRAP,
    ACTION_TOGGLE_SYNTAX_HIGHLIGHTING,
    ACTION_SET_SYNTAX,
    ACTION_TOGGLE_HIGHLIGHT_CURRENT_LINE,
    ACTION_TOGGLE_HIGHLIGHT_MATCHING_BRACKETS,
    ACTION_TOGGLE_GIT_INDICATORS,
    ACTION_TOGGLE_INDENT_GUIDES,
    ACTION_TOGGLE_INSERT_SPACES,
    ACTION_TOGGLE_DETECT_INDENTATION,
    ACTION_CYCLE_TRIM_TRAILING_WHITESPACE_ON_SAVE,
    ACTION_TOGGLE_LINE_ENDING,
    ACTION_NEXT_THEME,
    ACTION_NEXT_RENDERER,
    ACTION_ZOOM_IN,
    ACTION_ZOOM_OUT,
    ACTION_ZOOM_RESET,
    ACTION_OPEN_ACTIONS,
    ACTION_UNDO,
    ACTION_REDO,
    ACTION_COPY,
    ACTION_CUT,
    ACTION_PASTE,
    ACTION_SELECT_WORD,
    ACTION_SELECT_ALL,
    ACTION_CLEAR_SELECTION,
    ACTION_DELETE_LINE,
    ACTION_DUPLICATE_LINE,
    ACTION_MOVE_LINE_UP,
    ACTION_MOVE_LINE_DOWN,
    ACTION_INSERT_NEW_LINE,
    ACTION_INSERT_LINE_BELOW,
    ACTION_INDENT,
    ACTION_UNINDENT,
    ACTION_TOGGLE_COMMENT,
    ACTION_DELETE_LEFT,
    ACTION_DELETE_TOKEN_LEFT,
    ACTION_DELETE_TOKEN_RIGHT,
    ACTION_DELETE_RIGHT,
    ACTION_MOVE_CURSOR_UP,
    ACTION_MOVE_CURSOR_DOWN,
    ACTION_MOVE_CURSOR_LEFT,
    ACTION_MOVE_CURSOR_RIGHT,
    ACTION_SELECT_UP,
    ACTION_SELECT_DOWN,
    ACTION_SELECT_LEFT,
    ACTION_SELECT_RIGHT,
    ACTION_ADD_CURSOR_ABOVE,
    ACTION_ADD_CURSOR_BELOW,
    ACTION_MOVE_CURSOR_TOKEN_LEFT,
    ACTION_MOVE_CURSOR_TOKEN_RIGHT,
    ACTION_SELECT_TOKEN_LEFT,
    ACTION_SELECT_TOKEN_RIGHT,
    ACTION_MOVE_TO_START_OF_LINE,
    ACTION_MOVE_TO_END_OF_LINE,
    ACTION_SELECT_TO_START_OF_LINE,
    ACTION_SELECT_TO_END_OF_LINE,
    ACTION_MOVE_TO_START_OF_FILE,
    ACTION_MOVE_TO_END_OF_FILE,
    ACTION_SELECT_TO_START_OF_FILE,
    ACTION_SELECT_TO_END_OF_FILE,
    ACTION_PAGE_UP,
    ACTION_PAGE_DOWN,
    ACTION_SELECT_PAGE_UP,
    ACTION_SELECT_PAGE_DOWN,
    ACTION_QUIT,
    ACTION_COUNT,
} Action_Id;

typedef void (*Action_Procedure)(void);

typedef struct action {
    Action_Id id;
    const char *name;
    const char *label;
    Action_Procedure procedure;
} Action;

typedef struct keybinding {
    int key;
    Action_Id action_id;
    const char *label;
} Keybinding;

ARRAY_OF(Keybinding, keybinding, Keybinding)

void action_open_settings(void) {
    editor_mode           = MODE_SETTINGS;
    settings_dialog_index = 0;

    dialog_scroll_reset(&settings_dialog_scroll);
}

void action_save_as(void) {
    open_save_as_dialog(SAVE_AS_ACTION_NONE, true);
}

void action_save_all(void) {
    (void)save_all();
}

void action_toggle_line_numbers(void) {
    toggle_setting_by_key("line_numbers");
}

void action_toggle_line_wrap(void) {
    toggle_setting_by_key("line_wrap");
}

void action_toggle_syntax_highlighting(void) {
    toggle_setting_by_key("syntax_highlighting");
}

void action_toggle_highlight_current_line(void) {
    toggle_setting_by_key("highlight_current_line");
}

void action_toggle_highlight_matching_brackets(void) {
    toggle_setting_by_key("highlight_matching_brackets");
}

void action_toggle_git_indicators(void) {
    toggle_setting_by_key("git_indicators");
}

void action_toggle_indent_guides(void) {
    toggle_setting_by_key("indent_guides");
}

void action_toggle_insert_spaces(void) {
    toggle_setting_by_key("insert_spaces");
}

void action_toggle_detect_indentation(void) {
    toggle_setting_by_key("detect_indentation");
}

void action_cycle_trim_trailing_whitespace_on_save(void) {
    toggle_setting_by_key("trim_trailing_whitespace_on_save");
}

void action_next_theme(void) {
    toggle_setting_by_key("theme");
}

void action_next_renderer(void) {
    toggle_setting_by_key("renderer");
}

void action_zoom_in(void) {
    if (!active_renderer_supports_font_size()) return;

    int current_size = get_configured_font_size();
    int next_size    = MIN(SETTING_FONT_SIZE_MAXIMUM, current_size + 1);

    if (next_size != settings.font_size) {
        settings.font_size = next_size;
        save_settings();
    }
}

void action_zoom_out(void) {
    if (!active_renderer_supports_font_size()) return;

    int current_size = get_configured_font_size();
    int next_size    = MAX(SETTING_FONT_SIZE_MINIMUM, current_size - 1);

    if (next_size != settings.font_size) {
        settings.font_size = next_size;
        save_settings();
    }
}

void action_zoom_reset(void) {
    if (!active_renderer_supports_font_size()) return;

    if (settings.font_size != SETTING_FONT_SIZE_DEFAULT) {
        settings.font_size = SETTING_FONT_SIZE_DEFAULT;
        save_settings();
    }
}

void open_actions_dialog(void);
void open_keybindings_dialog(void);
void reset_all_keybindings_and_save(void);

const Action actions[ACTION_COUNT] = {
    [ACTION_NEW_BUFFER]                          = { ACTION_NEW_BUFFER,                          "new_buffer",                          "New Buffer",                          new_buffer                           },
    [ACTION_SAVE]                                = { ACTION_SAVE,                                "save",                                "Save",                                request_save                         },
    [ACTION_SAVE_AS]                             = { ACTION_SAVE_AS,                             "save_as",                             "Save As",                             action_save_as                       },
    [ACTION_SAVE_ALL]                            = { ACTION_SAVE_ALL,                            "save_all",                            "Save All",                            action_save_all                      },
    [ACTION_RELOAD_BUFFER]                       = { ACTION_RELOAD_BUFFER,                       "reload_buffer",                       "Reload File from Disk",               reload_current_buffer                },
    [ACTION_CLOSE_BUFFER]                        = { ACTION_CLOSE_BUFFER,                        "close_buffer",                        "Close Buffer",                        request_close_buffer                 },
    [ACTION_BUFFER_LIST]                         = { ACTION_BUFFER_LIST,                         "buffer_list",                         "Buffer List",                         open_buffer_list                     },
    [ACTION_BUFFER_INFO]                         = { ACTION_BUFFER_INFO,                         "buffer_info",                         "Buffer Info",                         open_buffer_info                     },
    [ACTION_SPLIT_VIEW]                          = { ACTION_SPLIT_VIEW,                          "split_view",                          "Split View",                          split_view                           },
    [ACTION_SWITCH_VIEW]                         = { ACTION_SWITCH_VIEW,                         "switch_view",                         "Switch View",                         switch_view                          },
    [ACTION_FIND]                                = { ACTION_FIND,                                "find",                                "Find",                                open_find                            },
    [ACTION_FIND_LIST]                           = { ACTION_FIND_LIST,                           "find_list",                           "Find in File",                        open_find_list                       },
    [ACTION_FIND_IN_BUFFERS]                     = { ACTION_FIND_IN_BUFFERS,                     "find_in_buffers",                     "Find in Open Buffers",                open_find_in_buffers                 },
    [ACTION_FIND_IN_FOLDER]                      = { ACTION_FIND_IN_FOLDER,                      "find_in_folder",                      "Find in Folder",                      open_find_in_folder                  },
    [ACTION_GOTO_LINE]                           = { ACTION_GOTO_LINE,                           "goto_line",                           "Go to Line",                          open_goto_line                       },
    [ACTION_JUMP_TO_MATCHING_BRACKET]            = { ACTION_JUMP_TO_MATCHING_BRACKET,            "jump_to_matching_bracket",            "Jump to Matching Bracket",            jump_to_matching_bracket             },
    [ACTION_NEXT_GIT_CHANGE]                     = { ACTION_NEXT_GIT_CHANGE,                     "next_git_change",                     "Next Git Change",                     jump_to_next_git_change              },
    [ACTION_PREVIOUS_GIT_CHANGE]                 = { ACTION_PREVIOUS_GIT_CHANGE,                 "previous_git_change",                 "Previous Git Change",                 jump_to_previous_git_change          },
    [ACTION_OPEN_FILE_EXPLORER]                  = { ACTION_OPEN_FILE_EXPLORER,                  "open_file_explorer",                  "Open File Explorer",                  open_file_explorer                   },
    [ACTION_OPEN_FOLDER]                         = { ACTION_OPEN_FOLDER,                         "open_folder",                         "Open Folder",                         open_folder_dialog                   },
    [ACTION_OPEN_SETTINGS]                       = { ACTION_OPEN_SETTINGS,                       "open_settings",                       "Open Settings",                       action_open_settings                 },
    [ACTION_OPEN_KEYBINDINGS]                    = { ACTION_OPEN_KEYBINDINGS,                    "open_keybindings",                    "Edit Keybindings",                    open_keybindings_dialog              },
    [ACTION_RESET_ALL_KEYBINDINGS]               = { ACTION_RESET_ALL_KEYBINDINGS,               "reset_all_keybindings",               "Reset All Keybindings",               reset_all_keybindings_and_save       },
    [ACTION_TOGGLE_LINE_NUMBERS]                 = { ACTION_TOGGLE_LINE_NUMBERS,                 "toggle_line_numbers",                 "Toggle Line Numbers",                 action_toggle_line_numbers           },
    [ACTION_TOGGLE_LINE_WRAP]                    = { ACTION_TOGGLE_LINE_WRAP,                    "toggle_line_wrap",                    "Toggle Line Wrap",                    action_toggle_line_wrap              },
    [ACTION_TOGGLE_SYNTAX_HIGHLIGHTING]          = { ACTION_TOGGLE_SYNTAX_HIGHLIGHTING,          "toggle_syntax_highlighting",          "Toggle Syntax Highlighting",          action_toggle_syntax_highlighting    },
    [ACTION_SET_SYNTAX]                          = { ACTION_SET_SYNTAX,                          "set_syntax",                          "Set Syntax / Language",               open_set_syntax_dialog               },
    [ACTION_TOGGLE_HIGHLIGHT_CURRENT_LINE]       = { ACTION_TOGGLE_HIGHLIGHT_CURRENT_LINE,       "toggle_highlight_current_line",       "Toggle Highlight Current Line",       action_toggle_highlight_current_line },
    [ACTION_TOGGLE_HIGHLIGHT_MATCHING_BRACKETS]  = { ACTION_TOGGLE_HIGHLIGHT_MATCHING_BRACKETS,  "toggle_highlight_matching_brackets",  "Toggle Highlight Matching Brackets",  action_toggle_highlight_matching_brackets },
    [ACTION_TOGGLE_GIT_INDICATORS]               = { ACTION_TOGGLE_GIT_INDICATORS,               "toggle_git_indicators",               "Toggle Git Indicators",               action_toggle_git_indicators         },
    [ACTION_TOGGLE_INDENT_GUIDES]                = { ACTION_TOGGLE_INDENT_GUIDES,                "toggle_indent_guides",                "Toggle Indent Guides",                action_toggle_indent_guides          },
    [ACTION_TOGGLE_INSERT_SPACES]                = { ACTION_TOGGLE_INSERT_SPACES,                "toggle_insert_spaces",                "Toggle Insert Spaces",                action_toggle_insert_spaces          },
    [ACTION_TOGGLE_DETECT_INDENTATION]           = { ACTION_TOGGLE_DETECT_INDENTATION,           "toggle_detect_indentation",           "Toggle Detect Indentation",           action_toggle_detect_indentation     },
    [ACTION_CYCLE_TRIM_TRAILING_WHITESPACE_ON_SAVE] = { ACTION_CYCLE_TRIM_TRAILING_WHITESPACE_ON_SAVE, "cycle_trim_trailing_whitespace_on_save", "Cycle Trim Trailing Whitespace on Save", action_cycle_trim_trailing_whitespace_on_save },
    [ACTION_TOGGLE_LINE_ENDING]                  = { ACTION_TOGGLE_LINE_ENDING,                  "toggle_line_ending",                  "Change Line Endings",                 toggle_current_buffer_line_ending    },
    [ACTION_NEXT_THEME]                          = { ACTION_NEXT_THEME,                          "next_theme",                          "Next Theme",                          action_next_theme                    },
    [ACTION_NEXT_RENDERER]                       = { ACTION_NEXT_RENDERER,                       "next_renderer",                       "Next Renderer",                       action_next_renderer                 },
    [ACTION_ZOOM_IN]                             = { ACTION_ZOOM_IN,                             "zoom_in",                             "Zoom In",                             action_zoom_in                       },
    [ACTION_ZOOM_OUT]                            = { ACTION_ZOOM_OUT,                            "zoom_out",                            "Zoom Out",                            action_zoom_out                      },
    [ACTION_ZOOM_RESET]                          = { ACTION_ZOOM_RESET,                          "zoom_reset",                          "Reset Zoom",                          action_zoom_reset                    },
    [ACTION_OPEN_ACTIONS]                        = { ACTION_OPEN_ACTIONS,                        "open_actions",                        "Open Actions",                        open_actions_dialog                  },
    [ACTION_UNDO]                                = { ACTION_UNDO,                                "undo",                                "Undo",                                undo                                 },
    [ACTION_REDO]                                = { ACTION_REDO,                                "redo",                                "Redo",                                redo                                 },
    [ACTION_COPY]                                = { ACTION_COPY,                                "copy",                                "Copy",                                copy_selection                       },
    [ACTION_CUT]                                 = { ACTION_CUT,                                 "cut",                                 "Cut",                                 cut                                  },
    [ACTION_PASTE]                               = { ACTION_PASTE,                               "paste",                               "Paste",                               paste                                },
    [ACTION_SELECT_WORD]                         = { ACTION_SELECT_WORD,                         "select_word",                         "Select Word / Next Occurrence",       select_word                          },
    [ACTION_SELECT_ALL]                          = { ACTION_SELECT_ALL,                          "select_all",                          "Select All",                          select_all                           },
    [ACTION_CLEAR_SELECTION]                     = { ACTION_CLEAR_SELECTION,                     "clear_selection",                     "Clear Selection",                     clear_selection                      },
    [ACTION_DELETE_LINE]                         = { ACTION_DELETE_LINE,                         "delete_line",                         "Delete Line",                         delete_line                          },
    [ACTION_DUPLICATE_LINE]                      = { ACTION_DUPLICATE_LINE,                      "duplicate_line",                      "Duplicate Line / Selection",          duplicate_line                       },
    [ACTION_MOVE_LINE_UP]                        = { ACTION_MOVE_LINE_UP,                        "move_line_up",                        "Move Line Up",                        move_lines_up                        },
    [ACTION_MOVE_LINE_DOWN]                      = { ACTION_MOVE_LINE_DOWN,                      "move_line_down",                      "Move Line Down",                      move_lines_down                      },
    [ACTION_INSERT_NEW_LINE]                     = { ACTION_INSERT_NEW_LINE,                     "insert_new_line",                     "Insert New Line",                     insert_new_line                      },
    [ACTION_INSERT_LINE_BELOW]                   = { ACTION_INSERT_LINE_BELOW,                   "insert_line_below",                   "Insert Line Below",                   insert_line_below                    },
    [ACTION_INDENT]                              = { ACTION_INDENT,                              "indent",                              "Indent",                              indent_or_insert_tab                 },
    [ACTION_UNINDENT]                            = { ACTION_UNINDENT,                            "unindent",                            "Unindent",                            unindent_lines                       },
    [ACTION_TOGGLE_COMMENT]                      = { ACTION_TOGGLE_COMMENT,                      "toggle_comment",                      "Toggle Comment",                      toggle_comment                       },
    [ACTION_DELETE_LEFT]                         = { ACTION_DELETE_LEFT,                         "delete_left",                         "Delete Left",                         delete_left                          },
    [ACTION_DELETE_TOKEN_LEFT]                   = { ACTION_DELETE_TOKEN_LEFT,                   "delete_token_left",                   "Delete Token Left",                   delete_token_left                    },
    [ACTION_DELETE_TOKEN_RIGHT]                  = { ACTION_DELETE_TOKEN_RIGHT,                  "delete_token_right",                  "Delete Token Right",                  delete_token_right                   },
    [ACTION_DELETE_RIGHT]                        = { ACTION_DELETE_RIGHT,                        "delete_right",                        "Delete Right",                        delete_right                         },
    [ACTION_MOVE_CURSOR_UP]                      = { ACTION_MOVE_CURSOR_UP,                      "move_cursor_up",                      "Move Cursor Up",                      move_cursor_up                       },
    [ACTION_MOVE_CURSOR_DOWN]                    = { ACTION_MOVE_CURSOR_DOWN,                    "move_cursor_down",                    "Move Cursor Down",                    move_cursor_down                     },
    [ACTION_MOVE_CURSOR_LEFT]                    = { ACTION_MOVE_CURSOR_LEFT,                    "move_cursor_left",                    "Move Cursor Left",                    move_cursor_left                     },
    [ACTION_MOVE_CURSOR_RIGHT]                   = { ACTION_MOVE_CURSOR_RIGHT,                   "move_cursor_right",                   "Move Cursor Right",                   move_cursor_right                    },
    [ACTION_SELECT_UP]                           = { ACTION_SELECT_UP,                           "select_up",                           "Select Up",                           select_up                            },
    [ACTION_SELECT_DOWN]                         = { ACTION_SELECT_DOWN,                         "select_down",                         "Select Down",                         select_down                          },
    [ACTION_SELECT_LEFT]                         = { ACTION_SELECT_LEFT,                         "select_left",                         "Select Left",                         select_left                          },
    [ACTION_SELECT_RIGHT]                        = { ACTION_SELECT_RIGHT,                        "select_right",                        "Select Right",                        select_right                         },
    [ACTION_ADD_CURSOR_ABOVE]                    = { ACTION_ADD_CURSOR_ABOVE,                    "add_cursor_above",                    "Add Cursor Above",                    add_cursor_above                     },
    [ACTION_ADD_CURSOR_BELOW]                    = { ACTION_ADD_CURSOR_BELOW,                    "add_cursor_below",                    "Add Cursor Below",                    add_cursor_below                     },
    [ACTION_MOVE_CURSOR_TOKEN_LEFT]              = { ACTION_MOVE_CURSOR_TOKEN_LEFT,              "move_cursor_token_left",              "Move Cursor Token Left",              move_cursor_token_left               },
    [ACTION_MOVE_CURSOR_TOKEN_RIGHT]             = { ACTION_MOVE_CURSOR_TOKEN_RIGHT,             "move_cursor_token_right",             "Move Cursor Token Right",             move_cursor_token_right              },
    [ACTION_SELECT_TOKEN_LEFT]                   = { ACTION_SELECT_TOKEN_LEFT,                   "select_token_left",                   "Select Token Left",                   select_token_left                    },
    [ACTION_SELECT_TOKEN_RIGHT]                  = { ACTION_SELECT_TOKEN_RIGHT,                  "select_token_right",                  "Select Token Right",                  select_token_right                   },
    [ACTION_MOVE_TO_START_OF_LINE]               = { ACTION_MOVE_TO_START_OF_LINE,               "move_to_start_of_line",               "Move to Start of Line",               move_cursor_to_start_of_line         },
    [ACTION_MOVE_TO_END_OF_LINE]                 = { ACTION_MOVE_TO_END_OF_LINE,                 "move_to_end_of_line",                 "Move to End of Line",                 move_cursor_to_end_of_line           },
    [ACTION_SELECT_TO_START_OF_LINE]             = { ACTION_SELECT_TO_START_OF_LINE,             "select_to_start_of_line",             "Select to Start of Line",             select_to_start_of_line              },
    [ACTION_SELECT_TO_END_OF_LINE]               = { ACTION_SELECT_TO_END_OF_LINE,               "select_to_end_of_line",               "Select to End of Line",               select_to_end_of_line                },
    [ACTION_MOVE_TO_START_OF_FILE]               = { ACTION_MOVE_TO_START_OF_FILE,               "move_to_start_of_file",               "Move to Start of File",               move_cursor_to_start_of_file         },
    [ACTION_MOVE_TO_END_OF_FILE]                 = { ACTION_MOVE_TO_END_OF_FILE,                 "move_to_end_of_file",                 "Move to End of File",                 move_cursor_to_end_of_file           },
    [ACTION_SELECT_TO_START_OF_FILE]             = { ACTION_SELECT_TO_START_OF_FILE,             "select_to_start_of_file",             "Select to Start of File",             select_to_start_of_file              },
    [ACTION_SELECT_TO_END_OF_FILE]               = { ACTION_SELECT_TO_END_OF_FILE,               "select_to_end_of_file",               "Select to End of File",               select_to_end_of_file                },
    [ACTION_PAGE_UP]                             = { ACTION_PAGE_UP,                             "page_up",                             "Page Up",                             move_cursor_one_page_up              },
    [ACTION_PAGE_DOWN]                           = { ACTION_PAGE_DOWN,                           "page_down",                           "Page Down",                           move_cursor_one_page_down            },
    [ACTION_SELECT_PAGE_UP]                      = { ACTION_SELECT_PAGE_UP,                      "select_page_up",                      "Select Page Up",                      select_page_up                       },
    [ACTION_SELECT_PAGE_DOWN]                    = { ACTION_SELECT_PAGE_DOWN,                    "select_page_down",                    "Select Page Down",                    select_page_down                     },
    [ACTION_QUIT]                                = { ACTION_QUIT,                                "quit",                                "Quit",                                request_quit                         },
};

_Static_assert(sizeof(actions) / sizeof(actions[0]) == ACTION_COUNT, "actions table must match ACTION_COUNT");

const int action_count = ACTION_COUNT;

const Keybinding default_keybindings[] = {
#if defined(__APPLE__)
    { COMMAND_KEY('n'),           ACTION_NEW_BUFFER,               "Cmd/Opt+N"       },
    { ALT_KEY('n'),               ACTION_NEW_BUFFER,               NULL              },
    { CONTROL_KEY('n'),           ACTION_NEW_BUFFER,               NULL              },
    { COMMAND_KEY('s'),           ACTION_SAVE,                     "Cmd/Opt+S"       },
    { ALT_KEY('s'),               ACTION_SAVE,                     NULL              },
    { CONTROL_KEY('s'),           ACTION_SAVE,                     NULL              },
    { COMMAND_SHIFT_KEY('s'),     ACTION_SAVE_AS,                  "Cmd/Opt+Shift+S" },
    { ALT_SHIFT_KEY('s'),         ACTION_SAVE_AS,                  NULL              },
    { CONTROL_SHIFT_KEY('s'),     ACTION_SAVE_AS,                  NULL              },
    { COMMAND_KEY('w'),           ACTION_CLOSE_BUFFER,             "Cmd/Opt+W"       },
    { ALT_KEY('w'),               ACTION_CLOSE_BUFFER,             NULL              },
    { CONTROL_KEY('w'),           ACTION_CLOSE_BUFFER,             NULL              },
    { COMMAND_KEY('l'),           ACTION_BUFFER_LIST,              "Cmd/Opt+L"       },
    { ALT_KEY('l'),               ACTION_BUFFER_LIST,              NULL              },
    { CONTROL_KEY('l'),           ACTION_BUFFER_LIST,              NULL              },
    { COMMAND_KEY('i'),           ACTION_BUFFER_INFO,              "Cmd/Opt+I"       },
    { ALT_KEY('i'),               ACTION_BUFFER_INFO,              NULL              },
    { COMMAND_KEY('o'),           ACTION_OPEN_FILE_EXPLORER,       "Cmd/Opt+O"       },
    { ALT_KEY('o'),               ACTION_OPEN_FILE_EXPLORER,       NULL              },
    { CONTROL_KEY('o'),           ACTION_OPEN_FILE_EXPLORER,       NULL              },
    { COMMAND_SHIFT_KEY('o'),     ACTION_OPEN_FOLDER,              "Cmd/Opt+Shift+O" },
    { ALT_SHIFT_KEY('o'),         ACTION_OPEN_FOLDER,              NULL              },
    { CONTROL_SHIFT_KEY('o'),     ACTION_OPEN_FOLDER,              NULL              },
    { COMMAND_KEY(';'),           ACTION_SPLIT_VIEW,               "Cmd/Opt+;"       },
    { COMMAND_KEY(':'),           ACTION_SPLIT_VIEW,               NULL              },
    { ALT_KEY(';'),               ACTION_SPLIT_VIEW,               NULL              },
    { ALT_KEY(':'),               ACTION_SPLIT_VIEW,               NULL              },
    { CONTROL_KEY(';'),    ACTION_SPLIT_VIEW,               NULL              },
    { CONTROL_KEY(':'),    ACTION_SPLIT_VIEW,               NULL              },
    { COMMAND_KEY(','),           ACTION_SWITCH_VIEW,              "Cmd/Opt+,"       },
    { ALT_KEY(','),               ACTION_SWITCH_VIEW,              NULL              },
    { CONTROL_KEY(','),    ACTION_SWITCH_VIEW,              NULL              },
    { CONTROL_KEY('f'),           ACTION_FIND,                     "Ctrl+F"          },
    { COMMAND_KEY('f'),           ACTION_FIND_LIST,                "Cmd/Opt+F"       },
    { ALT_KEY('f'),               ACTION_FIND_LIST,                NULL              },
    { CONTROL_KEY('b'),           ACTION_FIND_LIST,                NULL              },
    { COMMAND_SHIFT_KEY('f'),     ACTION_FIND_IN_FOLDER,           "Cmd/Opt+Shift+F" },
    { ALT_SHIFT_KEY('f'),         ACTION_FIND_IN_FOLDER,           NULL              },
    { CONTROL_SHIFT_KEY('f'),     ACTION_FIND_IN_FOLDER,           NULL              },
    { COMMAND_KEY('g'),           ACTION_GOTO_LINE,                "Cmd/Opt+G"       },
    { ALT_KEY('g'),               ACTION_GOTO_LINE,                NULL              },
    { CONTROL_KEY('g'),           ACTION_GOTO_LINE,                NULL              },
    { ALT_KEY('m'),               ACTION_JUMP_TO_MATCHING_BRACKET, "Opt+M"           },
    { COMMAND_SHIFT_KEY('m'),     ACTION_JUMP_TO_MATCHING_BRACKET, NULL              },
    { COMMAND_SHIFT_KEY('p'),     ACTION_OPEN_SETTINGS,            "Cmd/Opt+Shift+P" },
    { ALT_SHIFT_KEY('p'),         ACTION_OPEN_SETTINGS,            NULL              },
    { CONTROL_SHIFT_KEY('p'),     ACTION_OPEN_SETTINGS,            NULL              },
    { COMMAND_KEY('p'),           ACTION_OPEN_ACTIONS,             "Cmd/Opt+P"       },
    { ALT_KEY('p'),               ACTION_OPEN_ACTIONS,             NULL              },
    { CONTROL_KEY('p'),           ACTION_OPEN_ACTIONS,             NULL              },
    { COMMAND_KEY('z'),           ACTION_UNDO,                     "Cmd/Opt+Z"       },
    { ALT_KEY('z'),               ACTION_UNDO,                     NULL              },
    { CONTROL_KEY('z'),           ACTION_UNDO,                     NULL              },
    { COMMAND_SHIFT_KEY('z'),     ACTION_REDO,                     "Cmd/Opt+Shift+Z" },
    { ALT_SHIFT_KEY('z'),         ACTION_REDO,                     NULL              },
    { COMMAND_KEY('r'),           ACTION_REDO,                     NULL              },
    { ALT_KEY('r'),               ACTION_REDO,                     NULL              },
    { COMMAND_KEY('y'),           ACTION_REDO,                     NULL              },
    { ALT_KEY('y'),               ACTION_REDO,                     NULL              },
    { CONTROL_SHIFT_KEY('z'),     ACTION_REDO,                     NULL              },
    { CONTROL_KEY('r'),           ACTION_REDO,                     NULL              },
    { CONTROL_KEY('y'),           ACTION_REDO,                     NULL              },
    { COMMAND_KEY('c'),           ACTION_COPY,                     "Cmd/Opt+C"       },
    { ALT_KEY('c'),               ACTION_COPY,                     NULL              },
    { CONTROL_KEY('c'),           ACTION_COPY,                     NULL              },
    { COMMAND_KEY('x'),           ACTION_CUT,                      "Cmd/Opt+X"       },
    { ALT_KEY('x'),               ACTION_CUT,                      NULL              },
    { CONTROL_KEY('x'),           ACTION_CUT,                      NULL              },
    { COMMAND_KEY('v'),           ACTION_PASTE,                    "Cmd/Opt+V"       },
    { ALT_KEY('v'),               ACTION_PASTE,                    NULL              },
    { CONTROL_KEY('v'),           ACTION_PASTE,                    NULL              },
    { COMMAND_KEY('d'),           ACTION_SELECT_WORD,              "Cmd/Opt+D"       },
    { ALT_KEY('d'),               ACTION_SELECT_WORD,              NULL              },
    { CONTROL_KEY('d'),           ACTION_SELECT_WORD,              NULL              },
    { COMMAND_SHIFT_KEY('d'),     ACTION_DUPLICATE_LINE,           "Cmd/Opt+Shift+D" },
    { ALT_SHIFT_KEY('d'),         ACTION_DUPLICATE_LINE,           NULL              },
    { CONTROL_SHIFT_KEY('d'),     ACTION_DUPLICATE_LINE,           NULL              },
    { COMMAND_SHIFT_KEY('k'),     ACTION_DELETE_LINE,              "Cmd/Opt+Shift+K" },
    { ALT_SHIFT_KEY('k'),         ACTION_DELETE_LINE,              NULL              },
    { CONTROL_SHIFT_KEY('k'),     ACTION_DELETE_LINE,              NULL              },
    { COMMAND_KEY('a'),           ACTION_SELECT_ALL,               "Cmd/Opt+A"       },
    { ALT_KEY('a'),               ACTION_SELECT_ALL,               NULL              },
    { CONTROL_KEY('a'),           ACTION_SELECT_ALL,               NULL              },
    { '\x1b',                     ACTION_CLEAR_SELECTION,          "Esc"             },
    { '\r',                       ACTION_INSERT_NEW_LINE,          "Enter"           },
    { COMMAND_ENTER,              ACTION_INSERT_LINE_BELOW,        "Cmd/Opt+Enter"   },
    { ALT_ENTER,                  ACTION_INSERT_LINE_BELOW,        NULL              },
    { CONTROL_ENTER,              ACTION_INSERT_LINE_BELOW,        NULL              },
    { '\t',                       ACTION_INDENT,                   "Tab"             },
    { SHIFT_TAB,                  ACTION_UNINDENT,                 "Shift+Tab"       },
    { COMMAND_KEY('/'),           ACTION_TOGGLE_COMMENT,           "Cmd/Opt+/"       },
    { COMMAND_KEY('\''),          ACTION_TOGGLE_COMMENT,           NULL              },
    { CONTROL_KEY('/'),    ACTION_TOGGLE_COMMENT,           NULL              },
    { CONTROL_KEY('\''),   ACTION_TOGGLE_COMMENT,           NULL              },
    { BACKSPACE,                  ACTION_DELETE_LEFT,              "Backspace"       },
    { DELETE,                     ACTION_DELETE_RIGHT,             "Delete"          },
    { ARROW_UP,                   ACTION_MOVE_CURSOR_UP,           "Up"              },
    { ARROW_DOWN,                 ACTION_MOVE_CURSOR_DOWN,         "Down"            },
    { ARROW_LEFT,                 ACTION_MOVE_CURSOR_LEFT,         "Left"            },
    { ARROW_RIGHT,                ACTION_MOVE_CURSOR_RIGHT,        "Right"           },
    { SHIFT_ARROW_UP,             ACTION_SELECT_UP,                "Shift+Up"        },
    { SHIFT_ARROW_DOWN,           ACTION_SELECT_DOWN,              "Shift+Down"      },
    { SHIFT_ARROW_LEFT,           ACTION_SELECT_LEFT,              "Shift+Left"      },
    { SHIFT_ARROW_RIGHT,          ACTION_SELECT_RIGHT,             "Shift+Right"     },
    { ALT_ARROW_UP,               ACTION_MOVE_LINE_UP,             "Opt+Up"          },
    { ALT_ARROW_DOWN,             ACTION_MOVE_LINE_DOWN,           "Opt+Down"        },
    { ALT_ARROW_LEFT,             ACTION_MOVE_CURSOR_TOKEN_LEFT,   "Opt+Left"        },
    { ALT_KEY('b'),               ACTION_MOVE_CURSOR_TOKEN_LEFT,   NULL              },
    { ALT_ARROW_RIGHT,            ACTION_MOVE_CURSOR_TOKEN_RIGHT,  "Opt+Right"       },
    { ALT_SHIFT_ARROW_UP,         ACTION_ADD_CURSOR_ABOVE,         "Opt+Shift+Up"    },
    { ALT_SHIFT_ARROW_DOWN,       ACTION_ADD_CURSOR_BELOW,         "Opt+Shift+Down"  },
    { ALT_SHIFT_ARROW_LEFT,       ACTION_SELECT_TOKEN_LEFT,        "Opt+Shift+Left"  },
    { ALT_SHIFT_ARROW_RIGHT,      ACTION_SELECT_TOKEN_RIGHT,       "Opt+Shift+Right" },
    { ALT_BACKSPACE,              ACTION_DELETE_TOKEN_LEFT,        "Opt+Backspace"   },
    { ALT_DELETE,                 ACTION_DELETE_TOKEN_RIGHT,       "Opt+Delete"      },
    { CONTROL_DELETE,             ACTION_DELETE_TOKEN_RIGHT,       NULL              },
    { COMMAND_ARROW_LEFT,         ACTION_MOVE_TO_START_OF_LINE,    "Cmd+Left"        },
    { HOME,                       ACTION_MOVE_TO_START_OF_LINE,    NULL              },
    { COMMAND_ARROW_RIGHT,        ACTION_MOVE_TO_END_OF_LINE,      "Cmd+Right"       },
    { END,                        ACTION_MOVE_TO_END_OF_LINE,      NULL              },
    { COMMAND_SHIFT_ARROW_LEFT,   ACTION_SELECT_TO_START_OF_LINE,  "Cmd+Shift+Left"  },
    { SHIFT_HOME,                 ACTION_SELECT_TO_START_OF_LINE,  NULL              },
    { COMMAND_SHIFT_ARROW_RIGHT,  ACTION_SELECT_TO_END_OF_LINE,    "Cmd+Shift+Right" },
    { SHIFT_END,                  ACTION_SELECT_TO_END_OF_LINE,    NULL              },
    { COMMAND_ARROW_UP,           ACTION_MOVE_TO_START_OF_FILE,    "Cmd+Up"          },
    { CONTROL_HOME,               ACTION_MOVE_TO_START_OF_FILE,    NULL              },
    { COMMAND_ARROW_DOWN,         ACTION_MOVE_TO_END_OF_FILE,      "Cmd+Down"        },
    { CONTROL_END,                ACTION_MOVE_TO_END_OF_FILE,      NULL              },
    { COMMAND_SHIFT_ARROW_UP,     ACTION_SELECT_TO_START_OF_FILE,  "Cmd+Shift+Up"    },
    { CONTROL_SHIFT_HOME,         ACTION_SELECT_TO_START_OF_FILE,  NULL              },
    { COMMAND_SHIFT_ARROW_DOWN,   ACTION_SELECT_TO_END_OF_FILE,    "Cmd+Shift+Down"  },
    { CONTROL_SHIFT_END,          ACTION_SELECT_TO_END_OF_FILE,    NULL              },
    { PAGE_UP,                    ACTION_PAGE_UP,                  "PageUp"          },
    { PAGE_DOWN,                  ACTION_PAGE_DOWN,                "PageDown"        },
    { SHIFT_PAGE_UP,              ACTION_SELECT_PAGE_UP,           "Shift+PageUp"    },
    { SHIFT_PAGE_DOWN,            ACTION_SELECT_PAGE_DOWN,         "Shift+PageDown"  },
    { COMMAND_KEY('+'),           ACTION_ZOOM_IN,                  "Cmd/Opt++"       },
    { COMMAND_KEY('='),           ACTION_ZOOM_IN,                  NULL              },
    { ALT_KEY('+'),               ACTION_ZOOM_IN,                  NULL              },
    { ALT_KEY('='),               ACTION_ZOOM_IN,                  NULL              },
    { CONTROL_KEY('+'),    ACTION_ZOOM_IN,                  NULL              },
    { CONTROL_KEY('='),    ACTION_ZOOM_IN,                  NULL              },
    { COMMAND_KEY('-'),           ACTION_ZOOM_OUT,                 "Cmd/Opt+-"       },
    { ALT_KEY('-'),               ACTION_ZOOM_OUT,                 NULL              },
    { CONTROL_KEY('-'),    ACTION_ZOOM_OUT,                 NULL              },
    { COMMAND_KEY('0'),           ACTION_ZOOM_RESET,               "Cmd/Opt+0"       },
    { ALT_KEY('0'),               ACTION_ZOOM_RESET,               NULL              },
    { CONTROL_KEY('0'),    ACTION_ZOOM_RESET,               NULL              },
    { COMMAND_KEY('q'),           ACTION_QUIT,                     "Cmd/Opt+Q"       },
    { ALT_KEY('q'),               ACTION_QUIT,                     NULL              },
    { CONTROL_KEY('q'),           ACTION_QUIT,                     NULL              },
#else
    { CONTROL_KEY('n'),           ACTION_NEW_BUFFER,               "Ctrl+N"          },
    { CONTROL_KEY('s'),           ACTION_SAVE,                     "Ctrl+S"          },
    { CONTROL_SHIFT_KEY('s'),     ACTION_SAVE_AS,                  "Ctrl+Shift+S"    },
    { CONTROL_KEY('w'),           ACTION_CLOSE_BUFFER,             "Ctrl+W"          },
    { CONTROL_KEY('l'),           ACTION_BUFFER_LIST,              "Ctrl+L"          },
    { ALT_KEY('i'),               ACTION_BUFFER_INFO,              "Alt+I"           },
    { CONTROL_KEY('o'),           ACTION_OPEN_FILE_EXPLORER,       "Ctrl+O"          },
    { CONTROL_SHIFT_KEY('o'),     ACTION_OPEN_FOLDER,              "Ctrl+Shift+O"    },
    { ALT_KEY(';'),               ACTION_SPLIT_VIEW,               "Alt+;"           },
    { ALT_KEY(':'),               ACTION_SPLIT_VIEW,               NULL              },
    { CONTROL_KEY(';'),    ACTION_SPLIT_VIEW,               NULL              },
    { CONTROL_KEY(':'),    ACTION_SPLIT_VIEW,               NULL              },
    { ALT_KEY(','),               ACTION_SWITCH_VIEW,              "Alt+,"           },
    { CONTROL_KEY(','),    ACTION_SWITCH_VIEW,              NULL              },
    { CONTROL_KEY('f'),           ACTION_FIND,                     "Ctrl+F"          },
    { ALT_KEY('f'),               ACTION_FIND_LIST,                "Alt+F"           },
    { CONTROL_KEY('b'),           ACTION_FIND_LIST,                NULL              },
    { ALT_SHIFT_KEY('f'),         ACTION_FIND_IN_FOLDER,           "Alt+Shift+F"     },
    { CONTROL_SHIFT_KEY('f'),     ACTION_FIND_IN_FOLDER,           NULL              },
    { COMMAND_SHIFT_KEY('f'),     ACTION_FIND_IN_FOLDER,           NULL              },
    { CONTROL_KEY('g'),           ACTION_GOTO_LINE,                "Ctrl+G"          },
    { ALT_KEY('m'),               ACTION_JUMP_TO_MATCHING_BRACKET, "Alt+M"           },
    { CONTROL_SHIFT_KEY('p'),     ACTION_OPEN_SETTINGS,            "Ctrl+Shift+P"    },
    { CONTROL_KEY('p'),           ACTION_OPEN_ACTIONS,             "Ctrl+P"          },
    { ALT_KEY('x'),               ACTION_OPEN_ACTIONS,             NULL              },
    { CONTROL_KEY('z'),           ACTION_UNDO,                     "Ctrl+Z"          },
    { CONTROL_KEY('r'),           ACTION_REDO,                     "Ctrl+R"          },
    { CONTROL_KEY('y'),           ACTION_REDO,                     NULL              },
    { CONTROL_SHIFT_KEY('z'),     ACTION_REDO,                     NULL              },
    { CONTROL_KEY('c'),           ACTION_COPY,                     "Ctrl+C"          },
    { CONTROL_KEY('x'),           ACTION_CUT,                      "Ctrl+X"          },
    { CONTROL_KEY('v'),           ACTION_PASTE,                    "Ctrl+V"          },
    { CONTROL_KEY('d'),           ACTION_SELECT_WORD,              "Ctrl+D"          },
    { CONTROL_SHIFT_KEY('d'),     ACTION_DUPLICATE_LINE,           "Ctrl+Shift+D"    },
    { CONTROL_SHIFT_KEY('k'),     ACTION_DELETE_LINE,              "Ctrl+Shift+K"    },
    { CONTROL_KEY('a'),           ACTION_SELECT_ALL,               "Ctrl+A"          },
    { '\x1b',                     ACTION_CLEAR_SELECTION,          "Esc"             },
    { '\r',                       ACTION_INSERT_NEW_LINE,          "Enter"           },
    { CONTROL_ENTER,              ACTION_INSERT_LINE_BELOW,        "Ctrl+Enter"      },
    { ALT_ENTER,                  ACTION_INSERT_LINE_BELOW,        NULL              },
    { COMMAND_ENTER,              ACTION_INSERT_LINE_BELOW,        NULL              },
    { '\t',                       ACTION_INDENT,                   "Tab"             },
    { SHIFT_TAB,                  ACTION_UNINDENT,                 "Shift+Tab"       },
    { CONTROL_KEY('/'),    ACTION_TOGGLE_COMMENT,           "Ctrl+/, Ctrl+'"  },
    { CONTROL_KEY('\''),   ACTION_TOGGLE_COMMENT,           NULL              },
    { COMMAND_KEY('/'),           ACTION_TOGGLE_COMMENT,           NULL              },
    { COMMAND_KEY('\''),          ACTION_TOGGLE_COMMENT,           NULL              },
    { BACKSPACE,                  ACTION_DELETE_LEFT,              "Backspace"       },
    { DELETE,                     ACTION_DELETE_RIGHT,             "Delete"          },
    { ARROW_UP,                   ACTION_MOVE_CURSOR_UP,           "Up"              },
    { ARROW_DOWN,                 ACTION_MOVE_CURSOR_DOWN,         "Down"            },
    { ARROW_LEFT,                 ACTION_MOVE_CURSOR_LEFT,         "Left"            },
    { ARROW_RIGHT,                ACTION_MOVE_CURSOR_RIGHT,        "Right"           },
    { SHIFT_ARROW_UP,             ACTION_SELECT_UP,                "Shift+Up"        },
    { SHIFT_ARROW_DOWN,           ACTION_SELECT_DOWN,              "Shift+Down"      },
    { SHIFT_ARROW_LEFT,           ACTION_SELECT_LEFT,              "Shift+Left"      },
    { SHIFT_ARROW_RIGHT,          ACTION_SELECT_RIGHT,             "Shift+Right"     },
    { ALT_ARROW_UP,               ACTION_MOVE_LINE_UP,             "Alt+Up"          },
    { ALT_ARROW_DOWN,             ACTION_MOVE_LINE_DOWN,           "Alt+Down"        },
    { ALT_ARROW_LEFT,             ACTION_MOVE_CURSOR_TOKEN_LEFT,   "Alt+Left"        },
    { ALT_KEY('b'),               ACTION_MOVE_CURSOR_TOKEN_LEFT,   NULL              },
    { ALT_ARROW_RIGHT,            ACTION_MOVE_CURSOR_TOKEN_RIGHT,  "Alt+Right"       },
    { ALT_SHIFT_ARROW_UP,         ACTION_ADD_CURSOR_ABOVE,         "Alt+Shift+Up"    },
    { ALT_SHIFT_ARROW_DOWN,       ACTION_ADD_CURSOR_BELOW,         "Alt+Shift+Down"  },
    { ALT_SHIFT_ARROW_LEFT,       ACTION_SELECT_TOKEN_LEFT,        "Alt+Shift+Left"  },
    { ALT_SHIFT_ARROW_RIGHT,      ACTION_SELECT_TOKEN_RIGHT,       "Alt+Shift+Right" },
    { ALT_BACKSPACE,              ACTION_DELETE_TOKEN_LEFT,        "Alt+Backspace"   },
    { CONTROL_DELETE,             ACTION_DELETE_TOKEN_RIGHT,       "Ctrl+Delete"     },
    { ALT_DELETE,                 ACTION_DELETE_TOKEN_RIGHT,       NULL              },
    { HOME,                       ACTION_MOVE_TO_START_OF_LINE,    "Home"            },
    { COMMAND_ARROW_LEFT,         ACTION_MOVE_TO_START_OF_LINE,    NULL              },
    { END,                        ACTION_MOVE_TO_END_OF_LINE,      "End"             },
    { COMMAND_ARROW_RIGHT,        ACTION_MOVE_TO_END_OF_LINE,      NULL              },
    { SHIFT_HOME,                 ACTION_SELECT_TO_START_OF_LINE,  "Shift+Home"      },
    { COMMAND_SHIFT_ARROW_LEFT,   ACTION_SELECT_TO_START_OF_LINE,  NULL              },
    { SHIFT_END,                  ACTION_SELECT_TO_END_OF_LINE,    "Shift+End"       },
    { COMMAND_SHIFT_ARROW_RIGHT,  ACTION_SELECT_TO_END_OF_LINE,    NULL              },
    { CONTROL_HOME,               ACTION_MOVE_TO_START_OF_FILE,    "Ctrl+Home"       },
    { CONTROL_END,                ACTION_MOVE_TO_END_OF_FILE,      "Ctrl+End"        },
    { CONTROL_SHIFT_HOME,         ACTION_SELECT_TO_START_OF_FILE,  "Ctrl+Shift+Home" },
    { CONTROL_SHIFT_END,          ACTION_SELECT_TO_END_OF_FILE,    "Ctrl+Shift+End"  },
    { COMMAND_ARROW_UP,           ACTION_MOVE_TO_START_OF_FILE,    NULL              },
    { COMMAND_ARROW_DOWN,         ACTION_MOVE_TO_END_OF_FILE,      NULL              },
    { COMMAND_SHIFT_ARROW_UP,     ACTION_SELECT_TO_START_OF_FILE,  NULL              },
    { COMMAND_SHIFT_ARROW_DOWN,   ACTION_SELECT_TO_END_OF_FILE,    NULL              },
    { PAGE_UP,                    ACTION_PAGE_UP,                  "PageUp"          },
    { PAGE_DOWN,                  ACTION_PAGE_DOWN,                "PageDown"        },
    { SHIFT_PAGE_UP,              ACTION_SELECT_PAGE_UP,           "Shift+PageUp"    },
    { SHIFT_PAGE_DOWN,            ACTION_SELECT_PAGE_DOWN,         "Shift+PageDown"  },
    { CONTROL_KEY('+'),    ACTION_ZOOM_IN,                  "Ctrl++"          },
    { CONTROL_KEY('='),    ACTION_ZOOM_IN,                  NULL              },
    { COMMAND_KEY('+'),           ACTION_ZOOM_IN,                  NULL              },
    { COMMAND_KEY('='),           ACTION_ZOOM_IN,                  NULL              },
    { CONTROL_KEY('-'),    ACTION_ZOOM_OUT,                 "Ctrl+-"          },
    { COMMAND_KEY('-'),           ACTION_ZOOM_OUT,                 NULL              },
    { CONTROL_KEY('0'),    ACTION_ZOOM_RESET,               "Ctrl+0"          },
    { COMMAND_KEY('0'),           ACTION_ZOOM_RESET,               NULL              },
    { CONTROL_KEY('q'),           ACTION_QUIT,                     "Ctrl+Q"          },
#endif
};

const int default_keybinding_count = (int)(sizeof(default_keybindings) / sizeof(default_keybindings[0]));

typedef enum {
    KEYBINDING_CAPTURE_NONE = 0,
    KEYBINDING_CAPTURE_REPLACE,
    KEYBINDING_CAPTURE_ADD,
    KEYBINDING_CAPTURE_CONFIRM_CONFLICT,
} Keybinding_Capture_State;

struct actions_state {
    Array_Keybinding active_keybindings;
    Array_String user_keybinding_labels;
    char cached_action_keybinding_labels[ACTION_COUNT][96];
    bool action_keybinding_labels_initialized;

    String action_dialog_query;
    Text_Input action_dialog_text_input;
    Array_Int action_dialog_entries;

    int action_dialog_index;
    Dialog_Scroll_State action_dialog_scroll;

    String keybindings_dialog_query;
    Text_Input keybindings_dialog_text_input;
    Array_Int keybindings_dialog_entries;

    int keybindings_dialog_index;
    Dialog_Scroll_State keybindings_dialog_scroll;

    Keybinding_Capture_State keybindings_capture;
    Action_Id keybindings_capture_action_id;
    int keybindings_pending_conflict_key;
    Action_Id keybindings_pending_conflict_owner;
    bool keybindings_pending_conflict_add_mode;
};

#define active_keybindings                    (active_editor_context->actions_state->active_keybindings)
#define user_keybinding_labels                (active_editor_context->actions_state->user_keybinding_labels)
#define cached_action_keybinding_labels       (active_editor_context->actions_state->cached_action_keybinding_labels)
#define action_keybinding_labels_initialized  (active_editor_context->actions_state->action_keybinding_labels_initialized)
#define action_dialog_query                   (active_editor_context->actions_state->action_dialog_query)
#define action_dialog_text_input              (active_editor_context->actions_state->action_dialog_text_input)
#define action_dialog_entries                 (active_editor_context->actions_state->action_dialog_entries)
#define action_dialog_index                   (active_editor_context->actions_state->action_dialog_index)
#define action_dialog_scroll                  (active_editor_context->actions_state->action_dialog_scroll)
#define keybindings_dialog_query              (active_editor_context->actions_state->keybindings_dialog_query)
#define keybindings_dialog_text_input         (active_editor_context->actions_state->keybindings_dialog_text_input)
#define keybindings_dialog_entries            (active_editor_context->actions_state->keybindings_dialog_entries)
#define keybindings_dialog_index              (active_editor_context->actions_state->keybindings_dialog_index)
#define keybindings_dialog_scroll             (active_editor_context->actions_state->keybindings_dialog_scroll)
#define keybindings_capture                   (active_editor_context->actions_state->keybindings_capture)
#define keybindings_capture_action_id         (active_editor_context->actions_state->keybindings_capture_action_id)
#define keybindings_pending_conflict_key      (active_editor_context->actions_state->keybindings_pending_conflict_key)
#define keybindings_pending_conflict_owner    (active_editor_context->actions_state->keybindings_pending_conflict_owner)
#define keybindings_pending_conflict_add_mode (active_editor_context->actions_state->keybindings_pending_conflict_add_mode)

bool is_keybinding_capture_active(void) {
    return editor_mode == MODE_KEYBINDINGS &&
           (keybindings_capture == KEYBINDING_CAPTURE_REPLACE || keybindings_capture == KEYBINDING_CAPTURE_ADD);
}

bool is_special_keybinding_base_key(int base_key) {
    if (base_key == '\r' || base_key == '\t' || base_key == BACKSPACE || base_key == DELETE) return true;
    if (base_key >= ARROW_UP && base_key <= PAGE_DOWN)                                       return true;
    if (base_key >= FUNCTION_KEY_1 && base_key <= FUNCTION_KEY_12)                           return true;

    return false;
}

bool is_bindable_keybinding_key(int key) {
    if (key == 0 || key == '\x1b') return false;

    int base_key  = key & KEY_CODE_MASK;
    int modifiers = key & ~KEY_CODE_MASK;

    if (is_special_keybinding_base_key(base_key)) {
        return true;
    }

    if (base_key >= 32 && base_key <= 126) {
        return (modifiers & (KEY_MODIFIER_CONTROL | KEY_MODIFIER_ALT | KEY_MODIFIER_COMMAND)) != 0;
    }

    return false;
}

int format_keybinding_key(int key, char *output, int output_capacity) {
    if (!output || output_capacity <= 0) return 0;

    output[0] = '\0';

    if (key == 0) return 0;

    int base_key  = key & KEY_CODE_MASK;
    int modifiers = key & ~KEY_CODE_MASK;
    int written   = 0;

    if ((modifiers & KEY_MODIFIER_COMMAND) != 0) {
        int added = snprintf(output + written, (size_t)(output_capacity - written), "Cmd+");
        if (added > 0) written = MIN(output_capacity - 1, written + added);
    }

    if ((modifiers & KEY_MODIFIER_CONTROL) != 0) {
        int added = snprintf(output + written, (size_t)(output_capacity - written), "Ctrl+");
        if (added > 0) written = MIN(output_capacity - 1, written + added);
    }

    if ((modifiers & KEY_MODIFIER_ALT) != 0) {
#if defined(__APPLE__)
        const char *alt_prefix = "Opt+";
#else
        const char *alt_prefix = "Alt+";
#endif
        int added = snprintf(output + written, (size_t)(output_capacity - written), "%s", alt_prefix);
        if (added > 0) written = MIN(output_capacity - 1, written + added);
    }

    if ((modifiers & KEY_MODIFIER_SHIFT) != 0) {
        int added = snprintf(output + written, (size_t)(output_capacity - written), "Shift+");
        if (added > 0) written = MIN(output_capacity - 1, written + added);
    }

    const char *base_name = NULL;
    char single_character[2] = { 0, 0 };
    char function_name[8]    = { 0 };

    switch (base_key) {
        case '\r':      base_name = "Enter"; break;
        case '\t':      base_name = "Tab"; break;
        case BACKSPACE: base_name = "Backspace"; break;
        case DELETE:    base_name = "Delete"; break;
        case '\x1b':    base_name = "Esc"; break;
        case ' ':       base_name = "Space"; break;
        case HOME:      base_name = "Home"; break;
        case END:       base_name = "End"; break;
        case PAGE_UP:   base_name = "PageUp"; break;
        case PAGE_DOWN: base_name = "PageDown"; break;
        case ARROW_UP:  base_name = "Up"; break;
        case ARROW_DOWN: base_name = "Down"; break;
        case ARROW_LEFT: base_name = "Left"; break;
        case ARROW_RIGHT: base_name = "Right"; break;
        default:
            if (base_key >= FUNCTION_KEY_1 && base_key <= FUNCTION_KEY_12) {
                snprintf(function_name, sizeof(function_name), "F%d", (base_key - FUNCTION_KEY_1) + 1);
                base_name = function_name;
            } else if (base_key >= 'a' && base_key <= 'z') {
                single_character[0] = (char)(base_key - 'a' + 'A');
                base_name           = single_character;
            } else if (base_key >= 33 && base_key <= 126) {
                single_character[0] = (char)base_key;
                base_name           = single_character;
            }
            break;
    }

    if (base_name != NULL && written < output_capacity - 1) {
        int added = snprintf(output + written, (size_t)(output_capacity - written), "%s", base_name);
        if (added > 0) written = MIN(output_capacity - 1, written + added);
    }

    return written;
}

bool string_equals_cstring_case_insensitive(String text, const char *cstring) {
    int length = (int)strlen(cstring);

    if (text.count != length) return false;

    for (int i = 0; i < length; i++) {
        if (ascii_to_lower((char)text.data[i]) != ascii_to_lower(cstring[i])) {
            return false;
        }
    }

    return true;
}

bool parse_keybinding_shortcut(String shortcut, int *output_key) {
    if (!output_key || shortcut.count <= 0) return false;

    int modifiers = 0;
    int position  = 0;
    String token  = { 0 };

    while (position <= shortcut.count) {
        int next_plus = -1;

        for (int i = position; i < shortcut.count; i++) {
            if (shortcut.data[i] == '+') {
                next_plus = i;
                break;
            }
        }

        if (next_plus == position && next_plus + 1 == shortcut.count) {
            token    = slice(shortcut, position, 1);
            position = shortcut.count + 1;
        } else if (next_plus >= 0) {
            token    = trim_string(slice(shortcut, position, next_plus - position));
            position = next_plus + 1;
        } else {
            token    = trim_string(slice(shortcut, position, shortcut.count - position));
            position = shortcut.count + 1;
        }

        if (token.count == 0) continue;

        if (position <= shortcut.count) {
            if (string_equals_cstring_case_insensitive(token, "Ctrl") || string_equals_cstring_case_insensitive(token, "Control")) {
                modifiers |= KEY_MODIFIER_CONTROL;
            } else if (string_equals_cstring_case_insensitive(token, "Alt") || string_equals_cstring_case_insensitive(token, "Opt") || string_equals_cstring_case_insensitive(token, "Option")) {
                modifiers |= KEY_MODIFIER_ALT;
            } else if (string_equals_cstring_case_insensitive(token, "Shift")) {
                modifiers |= KEY_MODIFIER_SHIFT;
            } else if (string_equals_cstring_case_insensitive(token, "Cmd") || string_equals_cstring_case_insensitive(token, "Command") || string_equals_cstring_case_insensitive(token, "Super")) {
                modifiers |= KEY_MODIFIER_COMMAND;
            } else {
                return false;
            }
        }
    }

    if (token.count == 0) return false;

    int base_key = 0;

    if (string_equals_cstring_case_insensitive(token, "Enter") || string_equals_cstring_case_insensitive(token, "Return")) {
        base_key = '\r';
    } else if (string_equals_cstring_case_insensitive(token, "Tab")) {
        base_key = '\t';
    } else if (string_equals_cstring_case_insensitive(token, "Backspace")) {
        base_key = BACKSPACE;
    } else if (string_equals_cstring_case_insensitive(token, "Delete")) {
        base_key = DELETE;
    } else if (string_equals_cstring_case_insensitive(token, "Esc") || string_equals_cstring_case_insensitive(token, "Escape")) {
        base_key = '\x1b';
    } else if (string_equals_cstring_case_insensitive(token, "Space")) {
        base_key = ' ';
    } else if (string_equals_cstring_case_insensitive(token, "Home")) {
        base_key = HOME;
    } else if (string_equals_cstring_case_insensitive(token, "End")) {
        base_key = END;
    } else if (string_equals_cstring_case_insensitive(token, "PageUp")) {
        base_key = PAGE_UP;
    } else if (string_equals_cstring_case_insensitive(token, "PageDown")) {
        base_key = PAGE_DOWN;
    } else if (string_equals_cstring_case_insensitive(token, "Up")) {
        base_key = ARROW_UP;
    } else if (string_equals_cstring_case_insensitive(token, "Down")) {
        base_key = ARROW_DOWN;
    } else if (string_equals_cstring_case_insensitive(token, "Left")) {
        base_key = ARROW_LEFT;
    } else if (string_equals_cstring_case_insensitive(token, "Right")) {
        base_key = ARROW_RIGHT;
    } else if ((token.data[0] == 'F' || token.data[0] == 'f') && (token.count == 2 || token.count == 3)) {
        int function_number = 0;
        bool valid_digits   = true;

        for (int i = 1; i < token.count; i++) {
            if (token.data[i] < '0' || token.data[i] > '9') {
                valid_digits = false;
                break;
            }

            function_number = function_number * 10 + (int)(token.data[i] - '0');
        }

        if (!valid_digits || function_number < 1 || function_number > 12) {
            return false;
        }

        base_key = FUNCTION_KEY_1 + (function_number - 1);
    } else if (token.count == 1 && token.data[0] >= 33 && token.data[0] <= 126) {
        u8 character = token.data[0];

        if (character >= 'A' && character <= 'Z') {
            character = (u8)(character - 'A' + 'a');
        }

        base_key = (int)character;
    } else {
        return false;
    }

    *output_key = modifiers | base_key;

    return true;
}

const Action *find_action_by_name(String name);

void free_active_keybindings(void) {
    for (int i = 0; i < user_keybinding_labels.count; i++) {
        string_free(&user_keybinding_labels.data[i]);
    }

    array_string_free(&user_keybinding_labels);
    array_keybinding_free(&active_keybindings);
    array_int_free(&keybindings_dialog_entries);
}

void set_active_keybinding(int key, Action_Id action_id, const char *label) {
    for (int i = 0; i < active_keybindings.count; i++) {
        if (active_keybindings.data[i].key == key) {
            active_keybindings.data[i].action_id = action_id;
            active_keybindings.data[i].label     = label;
            return;
        }
    }

    Keybinding binding = {
        .key       = key,
        .action_id = action_id,
        .label     = label,
    };

    array_keybinding_add(&active_keybindings, binding);
}

int collect_keys_for_action_from_array(const Keybinding *bindings, int binding_count, Action_Id action_id, int *output_keys, int maximum_keys) {
    int count = 0;

    for (int i = 0; i < binding_count; i++) {
        if (bindings[i].action_id != action_id) continue;

        int key        = bindings[i].key;
        bool duplicate = false;

        for (int existing_index = 0; existing_index < count; existing_index++) {
            if (output_keys[existing_index] == key) {
                duplicate = true;
                break;
            }
        }

        if (!duplicate && count < maximum_keys) {
            output_keys[count++] = key;
        }
    }

    return count;
}

int collect_action_keys(Action_Id action_id, int *output_keys, int maximum_keys) {
    const Keybinding *bindings = (active_keybindings.count > 0) ? active_keybindings.data : default_keybindings;
    int binding_count          = (active_keybindings.count > 0) ? active_keybindings.count : default_keybinding_count;

    return collect_keys_for_action_from_array(bindings, binding_count, action_id, output_keys, maximum_keys);
}

int collect_default_action_keys(Action_Id action_id, int *output_keys, int maximum_keys) {
    return collect_keys_for_action_from_array(default_keybindings, default_keybinding_count, action_id, output_keys, maximum_keys);
}

void format_action_keybindings_summary(Action_Id action_id, char *output, int output_capacity, bool decorated) {
    if (!output || output_capacity <= 0) return;

    output[0] = '\0';

    int keys[16];
    int key_count = collect_action_keys(action_id, keys, (int)(sizeof(keys) / sizeof(keys[0])));

    if (key_count == 0) {
        if (decorated) {
            snprintf(output, (size_t)output_capacity, "[ Unbound ]");
        }

        return;
    }

    int maximum_displayed = decorated ? 3 : 2;
    int displayed_count   = MIN(key_count, maximum_displayed);
    int written           = 0;

    for (int i = 0; i < displayed_count; i++) {
        char formatted_key[48];
        format_keybinding_key(keys[i], formatted_key, (int)sizeof(formatted_key));

        if (formatted_key[0] == '\0') continue;

        if (written > 0 && written < output_capacity - 1) {
            int separator_added = snprintf(output + written, (size_t)(output_capacity - written), decorated ? " " : ", ");
            if (separator_added > 0) written = MIN(output_capacity - 1, written + separator_added);
        }

        if (written < output_capacity - 1) {
            int added = snprintf(output + written, (size_t)(output_capacity - written), decorated ? "[ %s ]" : "%s", formatted_key);
            if (added > 0) written = MIN(output_capacity - 1, written + added);
        }
    }

    if (decorated && key_count > displayed_count && written < output_capacity - 1) {
        snprintf(output + written, (size_t)(output_capacity - written), " +%d", key_count - displayed_count);
    }
}

void refresh_action_keybinding_labels(void) {
    for (int i = 0; i < ACTION_COUNT; i++) {
        format_action_keybindings_summary((Action_Id)i, cached_action_keybinding_labels[i], (int)sizeof(cached_action_keybinding_labels[i]), false);
    }

    action_keybinding_labels_initialized = true;
}

bool is_action_keybinding_modified(Action_Id action_id) {
    int active_keys[16];
    int default_keys[16];
    int active_count  = collect_action_keys(action_id, active_keys, 16);
    int default_count = collect_default_action_keys(action_id, default_keys, 16);

    if (active_count != default_count) return true;

    for (int i = 0; i < active_count; i++) {
        bool found = false;

        for (int other_index = 0; other_index < default_count; other_index++) {
            if (active_keys[i] == default_keys[other_index]) {
                found = true;
                break;
            }
        }

        if (!found) return true;
    }

    return false;
}

void remove_all_keybindings_for_action_internal(Action_Id action_id) {
    for (int i = 0; i < active_keybindings.count; i++) {
        if (active_keybindings.data[i].action_id == action_id) {
            active_keybindings.data[i].action_id = ACTION_NONE;
            active_keybindings.data[i].label     = NULL;
        }
    }
}

void remove_keybinding_key_internal(int key) {
    for (int i = 0; i < active_keybindings.count; i++) {
        if (active_keybindings.data[i].key == key) {
            active_keybindings.data[i].action_id = ACTION_NONE;
            active_keybindings.data[i].label     = NULL;
        }
    }
}

void ensure_active_keybindings_initialized(void) {
    if (active_keybindings.count > 0) return;

    for (int i = 0; i < default_keybinding_count; i++) {
        array_keybinding_add(&active_keybindings, default_keybindings[i]);
    }
}

void reset_keybindings_to_defaults_for_settings_load(void) {
    for (int i = 0; i < user_keybinding_labels.count; i++) {
        string_free(&user_keybinding_labels.data[i]);
    }

    user_keybinding_labels.count = 0;
    active_keybindings.count     = 0;

    for (int i = 0; i < default_keybinding_count; i++) {
        array_keybinding_add(&active_keybindings, default_keybindings[i]);
    }

    refresh_action_keybinding_labels();
}

void parse_keybindings_settings_line(String line) {
    int equals_index = -1;

    for (int i = 0; i < line.count; i++) {
        if (line.data[i] == '=') {
            equals_index = i;
            break;
        }
    }

    if (equals_index <= 0) return;

    String left_side  = trim_string(slice(line, 0, equals_index));
    String right_side = trim_string(slice(line, equals_index + 1, line.count - (equals_index + 1)));

    if (left_side.count == 0 || right_side.count == 0) return;

    ensure_active_keybindings_initialized();

    const Action *action = find_action_by_name(left_side);

    if (action != NULL) {
        remove_all_keybindings_for_action_internal(action->id);

        if (string_equals_cstring_case_insensitive(right_side, "none")) {
            refresh_action_keybinding_labels();
            return;
        }

        int position = 0;

        while (position < right_side.count) {
            while (position < right_side.count && (right_side.data[position] == ' ' || right_side.data[position] == '\t')) {
                position += 1;
            }

            if (position >= right_side.count) break;

            int token_start = position;

            while (position < right_side.count && right_side.data[position] != ' ' && right_side.data[position] != '\t') {
                position += 1;
            }

            String token = slice(right_side, token_start, position - token_start);

            if (token.count > 1 && token.data[token.count - 1] == ',' && token.data[token.count - 2] != '+') {
                token = slice(token, 0, token.count - 1);
            }

            int parsed_key = 0;

            if (parse_keybinding_shortcut(token, &parsed_key)) {
                set_active_keybinding(parsed_key, action->id, NULL);
            }
        }

        refresh_action_keybinding_labels();
        return;
    }

    int legacy_key = 0;

    if (!parse_keybinding_shortcut(left_side, &legacy_key)) return;

    if (string_equals_cstring_case_insensitive(right_side, "none")) {
        set_active_keybinding(legacy_key, ACTION_NONE, NULL);
        refresh_action_keybinding_labels();
        return;
    }

    const Action *legacy_action = find_action_by_name(right_side);

    if (legacy_action != NULL) {
        set_active_keybinding(legacy_key, legacy_action->id, NULL);
        refresh_action_keybinding_labels();
    }
}

void append_keybindings_to_settings_content(String *content) {
    if (!content) return;

    bool has_modified_keybinding = false;

    for (int i = 0; i < ACTION_COUNT; i++) {
        if (is_action_keybinding_modified((Action_Id)i)) {
            has_modified_keybinding = true;
            break;
        }
    }

    if (!has_modified_keybinding) return;

    string_append_cstring(content, "\n[keybindings]\n");

    for (int i = 0; i < ACTION_COUNT; i++) {
        Action_Id action_id = (Action_Id)i;

        if (!is_action_keybinding_modified(action_id)) continue;

        int keys[16];
        int key_count = collect_action_keys(action_id, keys, 16);

        string_append_cstring(content, actions[i].name);
        string_append_cstring(content, " = ");

        if (key_count == 0) {
            string_append_cstring(content, "none\n");
            continue;
        }

        for (int key_index = 0; key_index < key_count; key_index++) {
            char formatted_key[48];
            format_keybinding_key(keys[key_index], formatted_key, (int)sizeof(formatted_key));

            if (formatted_key[0] == '\0') continue;

            if (key_index > 0) {
                string_append_byte(content, ' ');
            }

            string_append_cstring(content, formatted_key);
        }

        string_append_byte(content, '\n');
    }
}

void load_user_keybindings(void) {
    if (settings_had_keybindings_section && active_keybindings.count > 0) {
        refresh_action_keybinding_labels();
        return;
    }

    ensure_active_keybindings_initialized();

    char *config_directory = get_settings_directory_with_allocator(temporary_allocator);

    if (!config_directory || config_directory[0] == '\0') {
        refresh_action_keybinding_labels();
        return;
    }

    int directory_length   = (int)strlen(config_directory);
    char *keybindings_path = memory_allocate_uninitialized(temporary_allocator, (s64)directory_length + 13);

    snprintf(keybindings_path, (size_t)directory_length + 13, "%s/keybindings", config_directory);

    String content = { 0 };

    if (!platform_read_entire_file(keybindings_path, temporary_allocator, &content)) {
        refresh_action_keybinding_labels();
        return;
    }

    int line_start = 0;

    while (line_start < content.count) {
        int line_end = line_start;

        while (line_end < content.count && content.data[line_end] != '\n') {
            line_end += 1;
        }

        String line = trim_string(slice(content, line_start, line_end - line_start));
        line_start  = (line_end < content.count) ? (line_end + 1) : content.count;

        if (line.count == 0 || line.data[0] == '#') continue;

        parse_keybindings_settings_line(line);
    }

    refresh_action_keybinding_labels();
}

void replace_action_keybinding(Action_Id action_id, int new_key) {
    if (action_id < 0 || action_id >= ACTION_COUNT || !is_bindable_keybinding_key(new_key)) return;

    ensure_active_keybindings_initialized();
    remove_keybinding_key_internal(new_key);
    remove_all_keybindings_for_action_internal(action_id);
    set_active_keybinding(new_key, action_id, NULL);
    refresh_action_keybinding_labels();
    save_settings();
}

void add_action_keybinding(Action_Id action_id, int new_key) {
    if (action_id < 0 || action_id >= ACTION_COUNT || !is_bindable_keybinding_key(new_key)) return;

    ensure_active_keybindings_initialized();
    remove_keybinding_key_internal(new_key);
    set_active_keybinding(new_key, action_id, NULL);
    refresh_action_keybinding_labels();
    save_settings();
}

void unbind_action_keybindings(Action_Id action_id) {
    if (action_id < 0 || action_id >= ACTION_COUNT) return;

    ensure_active_keybindings_initialized();
    remove_all_keybindings_for_action_internal(action_id);
    refresh_action_keybinding_labels();
    save_settings();
}

void reset_action_keybindings_to_default(Action_Id action_id) {
    if (action_id < 0 || action_id >= ACTION_COUNT) return;

    ensure_active_keybindings_initialized();
    remove_all_keybindings_for_action_internal(action_id);

    for (int i = 0; i < default_keybinding_count; i++) {
        if (default_keybindings[i].action_id == action_id) {
            set_active_keybinding(default_keybindings[i].key, action_id, default_keybindings[i].label);
        }
    }

    refresh_action_keybinding_labels();
    save_settings();
}

void reset_all_keybindings_and_save(void) {
    reset_keybindings_to_defaults_for_settings_load();
    save_settings();
}

const Action *find_action_by_id(Action_Id action_id) {
    if (action_id < 0 || action_id >= ACTION_COUNT) return NULL;

    return &actions[action_id];
}

const Action *find_action_by_name(String name) {
    for (int i = 0; i < action_count; i++) {
        if (string_equals_cstring(name, actions[i].name)) {
            return &actions[i];
        }
    }

    return NULL;
}

const Action *find_action_for_key(int key) {
    const Keybinding *bindings = (active_keybindings.count > 0) ? active_keybindings.data : default_keybindings;
    int binding_count          = (active_keybindings.count > 0) ? active_keybindings.count : default_keybinding_count;

    for (int i = 0; i < binding_count; i++) {
        if (bindings[i].key == key) {
            return find_action_by_id(bindings[i].action_id);
        }
    }

    return NULL;
}

bool key_triggers_action(int key, Action_Id action_id) {
    const Action *action = find_action_for_key(key);

    return action != NULL && action->id == action_id;
}

const char *get_action_label(const Action *action) {
    if (!action) return "";

    if (action->id == ACTION_TOGGLE_LINE_ENDING) {
        if (buffers.count > 0 && get_current_buffer()->line_ending == LINE_ENDING_CRLF) {
            return "Change Line Endings to LF";
        }

        return "Change Line Endings to CRLF";
    }

    return action->label;
}

const char *get_action_keybinding_label(Action_Id action_id) {
    if (action_id < 0 || action_id >= ACTION_COUNT) return "";

    if (!action_keybinding_labels_initialized) {
        refresh_action_keybinding_labels();
    }

    return cached_action_keybinding_labels[action_id];
}

bool is_action_available(Action_Id action_id) {
    if (action_id == ACTION_OPEN_FOLDER) {
        return active_editor_context != NULL && active_editor_context->detached_mode;
    }

    if (action_id == ACTION_NEXT_RENDERER) {
        return !(active_editor_context != NULL && active_editor_context->detached_mode) && get_renderer_count() > 1;
    }

    return true;
}

Editor_Mode popup_mode_for_action(Action_Id action_id) {
    switch (action_id) {
        case ACTION_OPEN_SETTINGS:      return MODE_SETTINGS;
        case ACTION_OPEN_KEYBINDINGS:   return MODE_KEYBINDINGS;
        case ACTION_OPEN_ACTIONS:       return MODE_ACTIONS;
        case ACTION_OPEN_FILE_EXPLORER: return MODE_FILE_EXPLORER;
        case ACTION_OPEN_FOLDER:        return MODE_OPEN_FOLDER;
        case ACTION_BUFFER_LIST:        return MODE_BUFFER_LIST;
        case ACTION_BUFFER_INFO:        return MODE_BUFFER_INFO;
        case ACTION_FIND:               return MODE_FIND;
        case ACTION_FIND_LIST:          return MODE_FIND_LIST;
        case ACTION_FIND_IN_BUFFERS:    return MODE_FIND_IN_BUFFERS;
        case ACTION_FIND_IN_FOLDER:     return MODE_FIND_IN_FOLDER;
        case ACTION_GOTO_LINE:          return MODE_GOTO_LINE;
        case ACTION_SAVE_AS:            return MODE_SAVE_AS;
        case ACTION_SET_SYNTAX:         return MODE_SET_SYNTAX;
        default:                        return MODE_NORMAL;
    }
}

void close_active_popup(void) {
    switch (editor_mode) {
        case MODE_NORMAL:
            break;

        case MODE_CONFIRM_QUIT:
            reset_quit_discard_flags();
            editor_mode = MODE_NORMAL;
            break;

        case MODE_CONFIRM_OPEN_FOLDER:
            cancel_pending_open_folder();
            break;

        case MODE_CONFIRM_CLOSE:
            editor_mode = MODE_NORMAL;
            break;

        case MODE_CONFIRM_EXTERNAL_CHANGE:
            confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_CANCEL);
            break;

        case MODE_CONFIRM_OVERWRITE:
            cancel_save_as();
            break;

        case MODE_ERROR_DIALOG:
            editor_mode = MODE_NORMAL;
            break;

        case MODE_SETTINGS:
            editor_mode = MODE_NORMAL;
            break;

        case MODE_FIND:
            close_find();
            break;

        case MODE_FIND_LIST:
            cancel_find_list();
            break;

        case MODE_FIND_IN_BUFFERS:
            cancel_find_in_buffers();
            break;

        case MODE_FIND_IN_FOLDER:
            cancel_find_in_folder();
            break;

        case MODE_FILE_EXPLORER:
            close_file_explorer();
            break;

        case MODE_OPEN_FOLDER:
            close_folder_dialog();
            break;

        case MODE_BUFFER_LIST:
            editor_mode = MODE_NORMAL;
            break;

        case MODE_BUFFER_INFO:
            close_buffer_info();
            break;

        case MODE_SAVE_AS:
            cancel_save_as();
            break;

        case MODE_ACTIONS:
            editor_mode = MODE_NORMAL;
            break;

        case MODE_GOTO_LINE:
            cancel_goto_line();
            break;

        case MODE_SET_SYNTAX:
            close_set_syntax_dialog();
            break;

        case MODE_KEYBINDINGS:
            keybindings_capture                = KEYBINDING_CAPTURE_NONE;
            keybindings_capture_action_id      = ACTION_NONE;
            keybindings_pending_conflict_key   = 0;
            keybindings_pending_conflict_owner = ACTION_NONE;
            editor_mode                        = MODE_NORMAL;
            break;
    }
}

bool execute_action(Action_Id action_id) {
    const Action *action = find_action_by_id(action_id);

    if (!action || !action->procedure) return false;
    if (!is_action_available(action->id)) return false;

    if (editor_mode != MODE_NORMAL && popup_mode_for_action(action->id) != MODE_NORMAL) {
        close_active_popup();
    }

    action->procedure();

    return true;
}

bool execute_action_for_key(int key) {
    const Action *action = find_action_for_key(key);

    if (!action) return false;

    return execute_action(action->id);
}

typedef struct action_match_candidate {
    int action_index;
    int score;
} Action_Match_Candidate;

int compare_action_match_candidates(const void *left_pointer, const void *right_pointer) {
    const Action_Match_Candidate *left  = (const Action_Match_Candidate *)left_pointer;
    const Action_Match_Candidate *right = (const Action_Match_Candidate *)right_pointer;

    if (left->score != right->score) {
        return (left->score > right->score) ? -1 : 1;
    }

    if (left->action_index != right->action_index) {
        return (left->action_index < right->action_index) ? -1 : 1;
    }

    return 0;
}

void rebuild_action_dialog_entries(void) {
    action_dialog_entries.count = 0;

    if (action_dialog_query.count == 0) {
        for (int i = 0; i < action_count; i++) {
            if (!is_action_available(actions[i].id)) continue;

            array_int_add(&action_dialog_entries, i);
        }
    } else {
        Action_Match_Candidate *candidates = memory_allocate_uninitialized(temporary_allocator, sizeof(Action_Match_Candidate) * (s64)action_count);
        int candidate_count                = 0;

        for (int i = 0; i < action_count; i++) {
            if (!is_action_available(actions[i].id)) continue;

            Fuzzy_Match_Result label_match    = fuzzy_match_cstring(get_action_label(&actions[i]), action_dialog_query);
            Fuzzy_Match_Result name_match     = fuzzy_match_cstring(actions[i].name, action_dialog_query);
            Fuzzy_Match_Result shortcut_match = fuzzy_match_cstring(get_action_keybinding_label(actions[i].id), action_dialog_query);

            if (!label_match.matched && !name_match.matched && !shortcut_match.matched) continue;

            int score = FUZZY_SCORE_NEGATIVE_INFINITY;

            if (label_match.matched) {
                score = label_match.score + 6;
            }

            if (name_match.matched && name_match.score > score) {
                score = name_match.score;
            }

            if (shortcut_match.matched && shortcut_match.score - 4 > score) {
                score = shortcut_match.score - 4;
            }

            candidates[candidate_count++] = (Action_Match_Candidate) {
                .action_index = i,
                .score        = score,
            };
        }

        if (candidate_count > 1) {
            qsort(candidates, (size_t)candidate_count, sizeof(Action_Match_Candidate), compare_action_match_candidates);
        }

        for (int i = 0; i < candidate_count; i++) {
            array_int_add(&action_dialog_entries, candidates[i].action_index);
        }
    }

    action_dialog_index = 0;

    dialog_scroll_reset(&action_dialog_scroll);
}

void open_actions_dialog(void) {
    action_dialog_query.count = 0;

    text_input_reset_keeping_text(&action_dialog_text_input);

    editor_mode = MODE_ACTIONS;

    rebuild_action_dialog_entries();
}

void rebuild_keybindings_dialog_entries(void) {
    keybindings_dialog_entries.count = 0;

    if (keybindings_dialog_query.count == 0) {
        for (int i = 0; i < action_count; i++) {
            if (!is_action_available(actions[i].id)) continue;

            array_int_add(&keybindings_dialog_entries, i);
        }
    } else {
        Action_Match_Candidate *candidates = memory_allocate_uninitialized(temporary_allocator, sizeof(Action_Match_Candidate) * (s64)action_count);
        int candidate_count                = 0;

        for (int i = 0; i < action_count; i++) {
            if (!is_action_available(actions[i].id)) continue;

            Fuzzy_Match_Result label_match    = fuzzy_match_cstring(get_action_label(&actions[i]), keybindings_dialog_query);
            Fuzzy_Match_Result name_match     = fuzzy_match_cstring(actions[i].name, keybindings_dialog_query);
            Fuzzy_Match_Result shortcut_match = fuzzy_match_cstring(get_action_keybinding_label(actions[i].id), keybindings_dialog_query);

            if (!label_match.matched && !name_match.matched && !shortcut_match.matched) continue;

            int score = FUZZY_SCORE_NEGATIVE_INFINITY;

            if (label_match.matched) {
                score = label_match.score + 6;
            }

            if (name_match.matched && name_match.score > score) {
                score = name_match.score;
            }

            if (shortcut_match.matched && shortcut_match.score > score) {
                score = shortcut_match.score;
            }

            candidates[candidate_count++] = (Action_Match_Candidate) {
                .action_index = i,
                .score        = score,
            };
        }

        if (candidate_count > 1) {
            qsort(candidates, (size_t)candidate_count, sizeof(Action_Match_Candidate), compare_action_match_candidates);
        }

        for (int i = 0; i < candidate_count; i++) {
            array_int_add(&keybindings_dialog_entries, candidates[i].action_index);
        }
    }

    if (keybindings_dialog_entries.count == 0) {
        keybindings_dialog_index = 0;
    } else {
        keybindings_dialog_index = MIN(MAX(0, keybindings_dialog_index), keybindings_dialog_entries.count - 1);
    }

    dialog_scroll_reset(&keybindings_dialog_scroll);
}

void cancel_keybinding_capture(void) {
    keybindings_capture                = KEYBINDING_CAPTURE_NONE;
    keybindings_capture_action_id      = ACTION_NONE;
    keybindings_pending_conflict_key   = 0;
    keybindings_pending_conflict_owner = ACTION_NONE;
    keybindings_pending_conflict_add_mode = false;
}

void open_keybindings_dialog(void) {
    keybindings_dialog_query.count = 0;
    keybindings_dialog_index       = 0;

    cancel_keybinding_capture();
    text_input_reset_keeping_text(&keybindings_dialog_text_input);

    editor_mode = MODE_KEYBINDINGS;

    rebuild_keybindings_dialog_entries();
}

void close_keybindings_dialog(void) {
    cancel_keybinding_capture();
    editor_mode = MODE_NORMAL;
}

void move_keybindings_dialog_selection(int delta) {
    wrap_list_selection_index(&keybindings_dialog_index, keybindings_dialog_entries.count, delta);
    dialog_scroll_follow_selection(&keybindings_dialog_scroll);
}

void start_keybinding_capture(bool add_mode) {
    if (keybindings_dialog_entries.count == 0) return;

    keybindings_dialog_index = MIN(MAX(0, keybindings_dialog_index), keybindings_dialog_entries.count - 1);
    int action_index         = keybindings_dialog_entries.data[keybindings_dialog_index];

    if (action_index < 0 || action_index >= ACTION_COUNT) return;

    keybindings_capture                   = add_mode ? KEYBINDING_CAPTURE_ADD : KEYBINDING_CAPTURE_REPLACE;
    keybindings_capture_action_id         = actions[action_index].id;
    keybindings_pending_conflict_key      = 0;
    keybindings_pending_conflict_owner    = ACTION_NONE;
    keybindings_pending_conflict_add_mode = add_mode;
}

void free_all_dialog_text_inputs(void) {
    text_input_free_history(&search_text_input);
    text_input_free_history(&save_as_text_input);
    text_input_free_history(&save_as_filter_text_input);
    text_input_free_history(&buffer_dialog_text_input);
    text_input_free_history(&file_explorer_text_input);
    text_input_free_history(&folder_dialog_text_input);
    text_input_free_history(&action_dialog_text_input);
    text_input_free_history(&keybindings_dialog_text_input);
    text_input_free_history(&goto_line_text_input);
    text_input_free_history(&set_syntax_dialog_text_input);
    array_cursor_state_free(&goto_line_saved_extra_cursors);
}

void free_actions_module_resources(void) {
    free_active_keybindings();
    string_free(&action_dialog_query);
    string_free(&keybindings_dialog_query);
    array_int_free(&action_dialog_entries);
}

void close_actions_dialog(void) {
    editor_mode = MODE_NORMAL;
}

void move_actions_dialog_selection(int delta) {
    wrap_list_selection_index(&action_dialog_index, action_dialog_entries.count, delta);
    dialog_scroll_follow_selection(&action_dialog_scroll);
}

void confirm_actions_dialog(void) {
    if (action_dialog_entries.count == 0) return;

    action_dialog_index = MIN(MAX(0, action_dialog_index), action_dialog_entries.count - 1);

    int action_index    = action_dialog_entries.data[action_dialog_index];
    Action_Id action_id = actions[action_index].id;

    editor_mode = MODE_NORMAL;

    execute_action(action_id);
}
